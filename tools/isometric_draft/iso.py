import numpy as np, subprocess, glob, sys
from scipy import ndimage as N
import cv2
def rm(f,v,u,wrap=False): return cv2.remap(f.astype(np.float32),u.astype(np.float32),v.astype(np.float32),cv2.INTER_LINEAR,borderMode=cv2.BORDER_WRAP if wrap else cv2.BORDER_REPLICATE).astype(np.float32)
from PIL import Image,ImageDraw,ImageFont
W='/home/claude/work/'; R=W+'main/'
T=32            # height-field samples per tile
E=64            # world pixels per tile edge; a diamond is 90x45 on screen
Hs=2**-.5
def noise(n,cell,seed):
    r=np.random.default_rng(seed); g=r.standard_normal((n//cell+4,)*2)
    z=cv2.resize(g,None,fx=cell,fy=cell,interpolation=cv2.INTER_CUBIC)[cell:cell+n,cell:cell+n]; return z/z.std()
def fbm(n,cell,seed,o=5):
    s=0
    for i in range(o):
        c=max(1,cell>>i); s=s+noise(n,c,seed+i)*.5**i
    return s/s.std()
def tile(name): return np.asarray(Image.open(glob.glob(W+f'dl/{name}/*Color*')[0]).convert('RGB').resize((1024,1024)),float)
def samp(t,u,v,scale):
    """bilinear sample; scale = texture pixels per world pixel"""
    u=(u*scale)%1024; v=(v*scale)%1024; return rm(t,v,u,True)
def tint(a,mean,con,sat=.6):
    l=a.mean(-1,keepdims=True); m=l.mean(); d=(l-m)+(a-a.mean((0,1))-(l-m))*sat
    return np.array(mean)+d*con/max(l.std(),1)
B={ # type index, liquid deep, liquid shallow, ground, cover, rock, peak
'Thea':(0,(18,66,112),(64,156,176),('Ground080',(206,182,128),13),('Grass005',(94,132,52),17),('Rock061',(118,110,100),26),(168,164,156)),
'Desert':(1,(206,168,110),(226,194,138),('Ground097',(212,160,100),15),('Ground102',(138,128,70),20),('Rock061',(158,92,58),30),(206,140,96)),
'Vulcanic':(2,(232,86,18),(255,150,40),('Ground095A',(88,68,62),14),('Rock062',(58,54,58),14),('Rock061',(78,56,52),22),(104,74,66)),
'Ice':(3,(24,78,128),(96,170,206),('Ice004',(170,206,226),20),('Snow006',(232,240,247),7),('Rock061',(140,156,176),26),(236,243,250))}
def kindmap(b,form,seed):
    o=subprocess.check_output([W+'scripts/dump',str(B[b][0]),str(form),str(seed)],text=True)
    m=np.array([[int(v) for v in l.split()] for l in o.splitlines()])
    return np.where((m==26)|((m>=42)&(m<89)),0,np.where((m==17)|((m>=89)&(m<136)),2,np.where(m>=136,3,1)))
def field(k,flat,seed):
    n=k.shape[0]*T; yy,xx=np.mgrid[0:n,0:n]; w1,w2=fbm(n,48,seed),fbm(n,48,seed+50)
    def soft(mask,s,warp=9):
        a=np.kron(mask.astype(float),np.ones((T,T))); a=N.gaussian_filter(a,s)
        return rm(a,yy+w1*warp,xx+w2*warp)
    liq=soft(k==0,13); cov=soft((k==2)|(k==3),11); mo=soft(k==3,9,7)
    inside=N.distance_transform_edt(mo>.5)/T; ridged=1-np.abs(fbm(n,40,seed+9,5))*.9; fine=fbm(n,10,seed+20,3)
    h=3*fbm(n,120,seed+3,4)+.5*fine
    land=np.clip((.5-liq)*4,-1,1); h=(h+9)*np.clip((.5-liq)*5,0,1)**.7
    bump=np.clip((mo-.42)*6,0,1)
    h=h+bump*(12+40*(1-np.exp(-inside/1.2))*(.62+.5*np.clip(ridged,-1,1))+3*fine)
    depth=np.clip((liq-.5)*3.2,0,1)
    for cx,cy,r in flat:
        d=np.hypot(xx/T-cx,yy/T-cy); f=np.clip((r+.8-d)/.8,0,1); f=f*f*(3-2*f); h=h*(1-f)+8*f
    return h,liq,cov,mo,depth,inside
def render(b,k,flat,cx,cy,w,hgt,seed=3,zoom=1.,planet=False):
    _,deep,shal,gr,co,ro,peak=B[b]; h,liq,cov,mo,depth,ins=field(k,flat,seed); n=h.shape[0]; p=E/T
    # light from the upper left of the screen = world -x
    gy,gx=np.gradient(h/p); nz=1/np.sqrt(1+gx**2+gy**2); L=np.array((-.80,-.18,.57)); L/=np.linalg.norm(L)
    dif=np.clip((-gx*L[0]-gy*L[1]+L[2])*nz,0,1)/L[2]
    sh=np.zeros_like(h); step=np.hypot(L[0],L[1])
    for i in range(1,70):
        q=rm(h,np.mgrid[0:n,0:n][0]+L[1]/step*i,np.mgrid[0:n,0:n][1]+L[0]/step*i) if i%2 else None
        if q is not None: sh=np.maximum(sh,np.clip((q-i*p*L[2]/step-h)/4,0,1))
    sh=N.gaussian_filter(sh,1.2); ao=np.clip((N.gaussian_filter(h,9)-h)/22,0,.45)
    # ray march from above for every screen pixel
    sx,sy=np.meshgrid((np.arange(w)-w/2)/zoom,(np.arange(hgt)-hgt/2)/zoom)
    a,c=sx/(2*Hs),sy/(2*.5*Hs)
    gu=lambda z:(cx*E+a+(c+z*1.0/(.5*Hs)/2), cy*E-a+(c+z*1.0/(.5*Hs)/2))
    U=np.full(sx.shape,np.nan); V=U.copy()
    zs=.87
    for z in np.arange(78,-1.01,-1.):
        u,v=gu(z*zs); hit=(rm(h,v/p,u/p)>=z)&np.isnan(U); U[hit]=u[hit]; V[hit]=v[hit]
    miss=np.isnan(U); u0,v0=gu(0); U[miss]=u0[miss]; V[miss]=v0[miss]
    at=lambda f:rm(f,V/p,U/p)
    hv,lq,cv,mv,dp,df,s,o=map(at,(h,liq,cov,mo,depth,dif,sh,ao)); slope=at(np.hypot(gx,gy))
    def mat(t,sc=1.15):
        im=tile(t[0]); im=tint(im,t[1],t[2]); x=samp(im,U,V,sc); y=samp(im,V+311,U+97,sc*.43); return .62*x+.38*y
    sm=lambda x,lo,hi:np.clip((x-lo)/(hi-lo),0,1)[...,None]
    macro=(1+.07*at(fbm(n,90,seed+70,4)))[...,None]
    G,C=mat(gr),mat(co); grain=at(fbm(n,6,seed+80,2)); rk=mat(ro,.9)
    RK=samp(tint(tile(ro[0]),ro[1],ro[2]),(U+V)*.5,hv*2.2+(U-V)*.25,1.4)*.55+rk*.45
    col=G*(1-(a1:=sm(cv+grain*.05,.44,.56)))+C*a1
    rockm=np.maximum(sm(mv+grain*.03,.40,.50)*sm(slope,.18,.6),sm(slope,.75,1.25)*(.0 if b=='Desert' else .8)); rockm=np.maximum(rockm,sm(mv,.55,.75))
    col=col*(1-rockm)+RK*rockm
    top=sm(hv+grain*4,36,50)*sm(-slope,-1.5,-.5)*sm(mv,.5,.7)*(.9 if b in('Ice','Thea') else .5); col=col*(1-top)+np.array(peak)*top
    col=col*macro
    light=(.50+.58*df*(1-.62*s))*(1-o); col=col*(light[...,None]*np.array((1.03,1.,.94))+(1-np.clip(light,0,1))[...,None]*np.array((-.02,.02,.10)))
    # liquid
    wet=sm(lq,.485,.515); x1=at(fbm(n,14,seed+90,3)); x2=at(fbm(n,7,seed+95,2)); d=dp[...,None]
    W0=np.array(shal)*(1-d)+np.array(deep)*d
    if b=='Vulcanic':
        cr=np.clip(1-np.abs(x1+.4*x2)*1.5,0,1)[...,None]; lava=samp(tint(tile('Lava004'),(196,62,14),26,.8),U,V,1.3); W0=lava*(.62+.38*(1-d))+np.array((255,170,50))*cr**2*.30
        glow=np.exp(-np.clip(.5-lq,0,1)*9)*(lq<.5); col=col+glow[...,None]*np.array((88,30,4))
    elif b=='Desert':
        W0=mat(('Ground093C',(222,190,136),8))*macro*(.90+.10*d); 
    else:
        W0=W0+(x1*5+np.clip(x2-1.1,0,2)*22)[...,None]*np.array((.8,1,1)); 
        foam=np.exp(-((lq-.535-.012*x1)/.012)**2)+.45*np.exp(-((lq-.60-.02*x1)/.012)**2); W0=W0+foam[...,None]*70
        beach=np.exp(-np.clip(.49-lq,0,1)*30)*(lq<.5); col=col*(1-.28*beach[...,None])
        if b=='Ice':
            fl=samp(tint(tile('Ice003'),(150,196,220),30,.5),U,V,.8); m=(np.clip((x1*.5+fbm(n,40,seed+30)[np.clip((V/p).astype(int),0,n-1),np.clip((U/p).astype(int),0,n-1)]-.55)*6,0,1)*(1-.4*dp))[...,None]; W0=W0*(1-m)+fl*m
    W0=W0*(1-.35*s[...,None])
    col=col*(1-wet)+W0*wet
    if planet:
        r=np.hypot(U/E-n/T/2,V/E-n/T/2); e=sm(-r,-(n/T/2),-(n/T/2-.15)); rim=sm(r,n/T/2-3,n/T/2)
        col=col*(1-.35*rim); col=col*e+np.array((6,8,20))*(1-e)
    return np.clip(col,0,255), (lambda x,y,z=8:((x-cx-(y-cy))*E*Hs*zoom+w/2,((x-cx+y-cy)*E*Hs*.5-z*zs)*zoom+hgt/2))
def sprite(b,n,s,frame=None):
    m=Image.open(R+f'data/Sprites/{b}/{n}.bmp').convert('RGBA'); H=m.height*8//15
    m=m.crop((0,0,m.width,H)) if frame is None else m.crop((frame*128,0,frame*128+128,128))
    a=np.asarray(m).copy()
    if frame is not None: a[...,3]=np.where(a[...,:3].max(-1)<14,0,a[...,3])
    if a[...,3].min()==255: a[...,3]=np.where(a[...,:3].sum(-1)==0,0,255)
    m=Image.fromarray(a); return m.resize((round(m.width*s),round(m.height*s)),Image.LANCZOS)
def shadow(img,sp,x,y,sq=.42,off=(0.55,.0),alpha=120):
    """ground shadow falling to the right"""
    a=sp.split()[3]; w,h=a.size; H=max(1,int(h*sq)); W2=int(w+h*off[0])
    t=a.transform((W2,H),Image.AFFINE,(1,1/sq*off[0]*sq*h/H*(H/h)/1,-h*off[0]*1.0+0,0,h/H,0),Image.BILINEAR)
    t=Image.fromarray(N.gaussian_filter(np.asarray(t,float),2).clip(0,255).astype('uint8')).point(lambda v:v*alpha//255)
    img.paste(Image.new('RGB',t.size,(8,10,26)),(int(x-w/2),int(y-H)),t)
def scene(b,k,cx,cy,blds,ships,w,h,zoom=1.,**kw):
    flat=[(x,y,r) for _,x,y,r in blds]; c,P=render(b,k,flat,cx,cy,w,h,zoom=zoom,**kw); im=Image.fromarray(c.astype('uint8'))
    for n,x,y,r in sorted(blds,key=lambda q:q[1]+q[2]):
        s=sprite(b,n,.72*zoom); X,Y=P(x,y); Y+=s.width*.2
        shadow(im,s,X,Y-s.width*.03); im.paste(s,(int(X-s.width/2),int(Y-s.height)),s)
    for n,x,y,f in ships:
        s=sprite(b,n,(1. if n!='scout' else .8)*zoom,f); X,Y=P(x,y); q=Image.new('L',s.size); q.paste(s.split()[3].point(lambda v:v*90//255)); im.paste(Image.new('RGB',s.size,(6,8,24)),(int(X+34*zoom-s.width/2),int(Y+4-s.height/2)),q.resize(s.size))
        im.paste(s,(int(X-s.width/2),int(Y-64*zoom-s.height/2)),s)
    return im

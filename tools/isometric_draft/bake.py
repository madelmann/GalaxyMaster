import iso,numpy as np,sys,os
from iso import *
from concurrent.futures import ProcessPoolExecutor
OUT=W+'main/data/Images/Surfaces/Isometric/'
def load():
    L=open(W+'scripts/match.txt').read().splitlines(); r=[]; i=0
    while i<len(L):
        p=L[i].split(); n=int(p[3]); s=[int(v) for v in p[5:]]
        r.append((p[1],list(B)[int(p[2])],n,list(zip(s[::2],s[1::2])),np.array([[int(v) for v in l.split()] for l in L[i+1:i+1+n]]))); i+=1+n
    return r
def bake(a):
    h,b,n,sites,m=a
    if os.path.exists(OUT+h+'.jpg'): return
    k=np.where((m==26)|((m>=42)&(m<89)),0,np.where((m==17)|((m>=89)&(m<136)),2,np.where(m>=136,3,1)))
    w=int(n*E*2**.5)+40; g=int(n*E/2**.5)+180
    c,_=render(b,k,[(x+.5,y+.5,1.9) for x,y in sites],n/2,n/2,w,g,seed=int(h[:4],16)%997,planet=True)
    Image.fromarray(c.astype('uint8')).save(OUT+h+'.jpg',quality=86)
if __name__=='__main__':
    os.makedirs(OUT,exist_ok=True); P=load(); P.sort(key=lambda a:-a[2])
    with ProcessPoolExecutor(2) as x: list(x.map(bake,P))
    print('done',len(P))

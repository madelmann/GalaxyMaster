unit UPlanetmapEdit;

interface

uses
  Windows, Messages, SysUtils, Classes, Graphics, Controls, Forms, Dialogs,
  DXDraws, DXClass, StdCtrls, ExtCtrls, DXInput;

const
     FILENAME_LENGTH    = 30;
     TILESIZE           = 64;
     PLANETMAPSIZE      = 48;
     SCROLLWIDTH        = 12;
     EMPIRE             =  0;
     BASEIMAGE          =  1;
     EXTENDEDIMAGE      =  2;
     PASSABLE           =  3;

type
    TPlanetMapTile = Record
                     Empire        : Integer;
                     BaseImage     : Word;
                     ExtendedImage : Word;
                     Passable      : Boolean;
                     ShipIndex     : LongInt;
                     Tag           : Integer;
                     end;

    TPlanetMap = Record
                 Map : Array[0..PLANETMAPSIZE - 1, 0..PLANETMAPSIZE - 1] of TPlanetMapTile;
                 end;

  TMainform = class(TForm)
    DXDraw: TDXDraw;
    TerrainList: TDXImageList;
    DXTimer: TDXTimer;
    Panel1: TPanel;
    TerrainComboBox: TComboBox;
    DXInput: TDXInput;
    Button1: TButton;
    Button2: TButton;
    Button3: TButton;
    OpenDlg: TOpenDialog;
    SaveDlg: TSaveDialog;
    TileComboBox: TComboBox;
    EditModeComboBox: TComboBox;
    InterfaceList: TDXImageList;
    procedure FormCreate(Sender: TObject);
    procedure DXTimerTimer(Sender: TObject; LagCount: Integer);
    procedure TerrainComboBoxChange(Sender: TObject);
    procedure Button1Click(Sender: TObject);
    procedure Button2Click(Sender: TObject);
    procedure Button3Click(Sender: TObject);
    procedure DXDrawMouseMove(Sender: TObject; Shift: TShiftState; X,
      Y: Integer);
    procedure DXDrawMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure EditModeComboBoxChange(Sender: TObject);
  private
    { Private declarations }
  public
    { Public declarations }
    sPathname      : String;
    iEditMode      : Integer;
    PlanetMap      : TPlanetMap;
    PlanetMapFile  : File of TPlanetMap;
    bEmpireGrid,
    bPlanetMapGrid : Boolean;
    imx,
    imy            : Integer;
    iMouseX,
    iMouseY        : Integer;
    iStartX,
    iStartY        : Integer;
    procedure      New;
    procedure      Load(Filename: String);
    procedure      Save(Filename: String);
    procedure      TileEngine(StartX, StartY: Integer);
  end;

var
  Mainform: TMainform;

implementation

{$R *.DFM}

procedure TMainform.New;
var x, y: Integer;
begin
for y := 0 to PLANETMAPSIZE - 1 do
    for x := 0 to PLANETMAPSIZE - 1 do
        with PlanetMap.Map[x, y] do
             begin
             Empire := 0;
             BaseImage := 0;
             ExtendedImage := 0;
             Passable := True;
             ShipIndex := -1;
             Tag := -1;
             end;
end;

procedure TMainform.Load(Filename: String);
begin
if (not FileExists(Filename)) then
   exit;

AssignFile(PlanetMapFile, Filename);
Reset(PlanetMapFile);
Read(PlanetMapFile, PlanetMap);
CloseFile(PlanetMapFile);
end;

procedure TMainform.Save(Filename: String);
begin
AssignFile(PlanetMapFile, Filename);
ReWrite(PlanetMapFile);
Write(PlanetMapFile, PlanetMap);
CloseFile(PlanetMapFile);
end;

procedure TMainform.FormCreate(Sender: TObject);
begin
sPathname := ExtractFilePath(Application.EXEName);

TerrainComboBox.ItemIndex := 2;
TerrainComboBoxChange(Self);

EditModeComboBox.ItemIndex := BASEIMAGE;
EditModeComboBoxChange(Self);

InterfaceList.Items.LoadFromFile(sPathname + 'interface.dxg');

if (ParamCount > 0) then
   begin
   Load(ParamStr(1));
   end
else
   begin
   New;
   end;

DXTimer.Enabled := True;
end;

procedure TMainform.TileEngine(StartX, StartY: Integer);
var LoopX, LoopY : Integer;
    tmpInt    : Integer;
begin
for LoopY := 0 to PLANETMAPSIZE - 1 do
    for LoopX := 0 to PLANETMAPSIZE - 1 do
        begin
        TerrainList.Items[0].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);

        tmpInt := PlanetMap.Map[LoopX, LoopY].BaseImage;
        if tmpInt > 0 then
           TerrainList.Items[tmpInt].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);
           
        if (iMouseX = LoopX) and (iMouseY = LoopY)
        and (iEditMode = BASEIMAGE) then
           TerrainList.Items[TileComboBox.ItemIndex].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);

        tmpInt := PlanetMap.Map[LoopX, LoopY].ExtendedImage;
        if tmpInt > 0 then
           TerrainList.Items[tmpInt].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);

        if (iEditMode = PASSABLE) then
           begin
           if PlanetMap.Map[LoopX, LoopY].Passable then
              InterfaceList.Items[2].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0)
           else
              InterfaceList.Items[3].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);
           end;

        if (iEditMode = EMPIRE) then
           begin
           if (PlanetMap.Map[LoopX, LoopY].Empire > 0) then
              InterfaceList.Items[3 + PlanetMap.Map[LoopX, LoopY].Empire].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);
           end;

        if (iMouseX = LoopX) and (iMouseY = LoopY) then
           case iEditMode of
                EMPIRE        : if (TileComboBox.ItemIndex > 0)
                                and (InterfaceList.Items.Count - 4 >= TileComboBox.ItemIndex) then
                                   InterfaceList.Items[3 + TileComboBox.ItemIndex].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);
                BASEIMAGE     : ; // muss vor ExtendedImage gezeichnet werden
                EXTENDEDIMAGE : TerrainList.Items[TileComboBox.ItemIndex].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);
                PASSABLE      : if PlanetMap.Map[LoopX, LoopY].Passable then
                                   InterfaceList.Items[2].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0)
                                else
                                   InterfaceList.Items[3].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);
           end;
        end;
end;

procedure TMainform.DXTimerTimer(Sender: TObject; LagCount: Integer);
begin
if (not DXDraw.CanDraw) then
   exit;

DXDraw.Surface.Fill(0);
TileEngine(iStartX, iStartY);
DXDraw.Flip;

DXInput.Update;

if (imx < TILESIZE) then
   if (iStartX > SCROLLWIDTH) then
      dec(iStartX, SCROLLWIDTH);
if (imy < TILESIZE) then
   if (iStartY > SCROLLWIDTH) then
      dec(iStartY, SCROLLWIDTH);
if (imx > DXDraw.SurfaceWidth - SCROLLWIDTH) then
   if (iStartX < TILESIZE * PLANETMAPSIZE - SCROLLWIDTH - DXDraw.SurfaceWidth) then
      inc(iStartX, SCROLLWIDTH);
if (imy > DXDraw.SurfaceHeight - SCROLLWIDTH) then
   if (iStartY < TILESIZE * PLANETMAPSIZE - SCROLLWIDTH - DXDraw.SurfaceHeight) then
      inc(iStartY, SCROLLWIDTH);
end;

procedure TMainform.TerrainComboBoxChange(Sender: TObject);
var i: Integer;
begin
TerrainList.Items.LoadFromFile(sPathname + 'Terrain_Planet_' + TerrainComboBox.Items[TerrainComboBox.ItemIndex] + '.dxg');

TileComboBox.Items.Clear;

for i := 0 to TerrainList.Items.Count - 1 do
    TileComboBox.Items.Add(TerrainList.Items[i].DisplayName);

TileComboBox.ItemIndex := 0;
end;

procedure TMainform.Button1Click(Sender: TObject);
begin
New;
end;

procedure TMainform.Button2Click(Sender: TObject);
begin
if (OpenDlg.Execute) then
   Load(OpenDlg.Filename);
end;

procedure TMainform.Button3Click(Sender: TObject);
begin
if (SaveDlg.Execute) then
   Save(SaveDlg.Filename);
end;

procedure TMainform.DXDrawMouseMove(Sender: TObject; Shift: TShiftState; X,
  Y: Integer);
begin
imx := X;
imy := Y;
iMouseX := (X + iStartX) div TILESIZE;
iMouseY := (Y + iStartY) div TILESIZE;
end;

procedure TMainform.DXDrawMouseDown(Sender: TObject; Button: TMouseButton;
  Shift: TShiftState; X, Y: Integer);
begin
iMouseX := (X + iStartX) div TILESIZE;
iMouseY := (Y + iStartY) div TILESIZE;

case iEditMode of
     EMPIRE        : PlanetMap.Map[iMouseX, iMouseY].Empire := TileComboBox.ItemIndex;
     BASEIMAGE     : PlanetMap.Map[iMouseX, iMouseY].BaseImage := TileComboBox.ItemIndex;
     EXTENDEDIMAGE : PlanetMap.Map[iMouseX, iMouseY].ExtendedImage := TileComboBox.ItemIndex;
     PASSABLE      : PlanetMap.Map[iMouseX, iMouseY].Passable := not PlanetMap.Map[iMouseX, iMouseY].Passable;
end;
end;

procedure TMainform.EditModeComboBoxChange(Sender: TObject);
begin
iEditMode := EditModeComboBox.ItemIndex;
end;

end.

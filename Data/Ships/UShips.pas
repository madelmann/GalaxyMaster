unit UShips;

interface

uses
  Windows, Messages, SysUtils, Variants, Classes, Graphics, Controls, Forms,
  Dialogs, Menus, ExtDlgs, StdCtrls, Buttons, ExtCtrls, Spin;

Const
     FILENAME_LENGTH = 30;
     MAX_ANIMATIONS  = 5;

type
    TCoord = Record
             Hours   : Integer;
             Minutes : Integer;
             Seconds : Integer;
             end;

    TCoord3D = Record
               X, Y, Z: TCoord;
               end;

    TRequirement = Array[0..3] of String[FILENAME_LENGTH];

    TResourcePackage = Record
                       Food     : Integer;                 //
                       Hydrogen : Integer;                 //
                       Iron     : Integer;                 //
                       Voltage  : Integer;                 //
                       Unused   : Integer;                 //
                       end;

    TSize = Array[0..2, 0..2] of Boolean;

    TEntity = Object
              Name : String[FILENAME_LENGTH];
              end;

    TShip = Object(TEntity)
            AttackRange        : Integer;                                       // Angriffsreichweite
            Damage             : Integer;                                       // Verursachter Schaden
            Dir                : Integer;                                       // Blickrichtung
            Frame              : Integer;                                       // Aktuelles Animationsbild
            GameState          : Integer;                                       // Aktueller Status
            HitPoints          : Integer;                                       // Derzeitige Trefferpunkte
            Image              : String[FILENAME_LENGTH];                       // Dateiname
            InOrbit            : String[FILENAME_LENGTH];                       //
            MaxFrames          : Array[0..MAX_ANIMATIONS - 1] of Integer;       // Anzahl der Bilder pro Animation
            MaxHitPoints       : Integer;                                       // Maximale Trefferpunkte
            MaxSpeed           : Integer;                                       // Maximale Geschwindigkeit
            Messages           : TList;                                         // Nachrichtenliste
            MoveAllowed        : Boolean;                                       // Gibt an ob sich das Schiff bewegen darf
            NewX,                                                               // Zielkoordinate(X)
            NewY               : Integer;                                       // Zielkoordinate(Y)
            Owner              : Integer;                                       // Spieler dem das Schiff gehört
            Position           : TCoord3D;                                      // Position im Weltall (fiktiv)
            Research_Needed    : TRequirement;                                  // Benötiges Wissen um diese Schiff herzustellen
            Resources_Carried  : TResourcePackage;                              // Resources carried
            Resources_Needed   : TResourcePackage;                              // Resources needed to build
            Resources_Produced : TResourcePackage;                              // Resources produced per hour
            Resources_Used     : TResourcePackage;                              // Resources needed per hour
            Size               : TSize;                                         // Größe des Schiffs in 48x48 Pixel
            SmoothX,                                                            // Flüssige Bewegungen
            SmoothY            : Integer;                                       // Flüssige Bewegungen
            Speed              : Integer;                                       // Aktuelle Geschwindigkeit
            Stage              : Integer;                                       // Ausbaustufe
            Target             : Integer;                                       // Aktuelles Ziel (Standard: kein Ziel = -1)
            Visible            : Boolean;                                       // Aktuelle Sichtbarkeit des Schiffs
            X, Y               : Integer;                                       // Position am Bildschirm
            end;

type
  TMainform = class(TForm)
    MainMenu1: TMainMenu;
    Datei1: TMenuItem;
    Neu1: TMenuItem;
    ffnen1: TMenuItem;
    Speichern1: TMenuItem;
    N1: TMenuItem;
    Beenden1: TMenuItem;
    OpenDlg: TOpenDialog;
    SaveDlg: TSaveDialog;
    OpenPictureDlg: TOpenPictureDialog;
    Label1: TLabel;
    NameEdit: TEdit;
    GroupBox1: TGroupBox;
    Label4: TLabel;
    Label5: TLabel;
    Label6: TLabel;
    Label7: TLabel;
    Label8: TLabel;
    Label9: TLabel;
    Label10: TLabel;
    Needed_Iron: TLabel;
    Needed_Voltage: TLabel;
    Needed_Water: TLabel;
    Needed_Hydrogen: TLabel;
    Produced_Iron: TLabel;
    Produced_Voltage: TLabel;
    Produced_Water: TLabel;
    Produced_Hydrogen: TLabel;
    Used_Iron: TLabel;
    Used_Voltage: TLabel;
    Used_Water: TLabel;
    Used_Hydrogen: TLabel;
    Label11: TLabel;
    Needed_Food: TLabel;
    Produced_Food: TLabel;
    Used_Food: TLabel;
    Bevel1: TBevel;
    ShipImage: TImage;
    Label2: TLabel;
    Image2: TImage;
    GroupBox2: TGroupBox;
    MoveAllowedCheckBox: TCheckBox;
    Label12: TLabel;
    MaxSpeedEdit: TSpinEdit;
    Label13: TLabel;
    MaxHitpointsEdit: TSpinEdit;
    Label14: TLabel;
    MaxFramesEdit: TSpinEdit;
    Label15: TLabel;
    DamageEdit: TSpinEdit;
    Label16: TLabel;
    AttackRangeEdit: TSpinEdit;
    GroupBox3: TGroupBox;
    RequirementEdit: TEdit;
    SpeedButton1: TSpeedButton;
    SpeedButton2: TSpeedButton;
    RequirementList: TListBox;
    procedure ShipImageMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure SpeedButton2Click(Sender: TObject);
    procedure SpeedButton1Click(Sender: TObject);
    procedure LabelMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure FormCreate(Sender: TObject);
    procedure ShipImageDblClick(Sender: TObject);
    procedure Speichern1Click(Sender: TObject);
    procedure ffnen1Click(Sender: TObject);
    procedure Neu1Click(Sender: TObject);
    procedure Beenden1Click(Sender: TObject);
  private
    { Private-Deklarationen }
  public
    { Public-Deklarationen }
    Ship     : TShip;
    ShipFile : File of TShip;
    procedure Draw_Size;
    procedure New;
    procedure Load(Filename: String);
    procedure Save(Filename: String);
  end;

var
  Mainform: TMainform;

implementation

{$R *.dfm}

procedure TMainform.Beenden1Click(Sender: TObject);
begin
Close;
end;

procedure TMainform.Neu1Click(Sender: TObject);
begin
New;
end;

procedure TMainform.ffnen1Click(Sender: TObject);
begin
if OpenDlg.Execute then
   begin
   Load(OpenDlg.FileName);
   end;
end;

procedure TMainform.FormCreate(Sender: TObject);
begin
if ParamCount > 0 then
   begin
   Load(ParamStr(1));
   end;
end;

procedure TMainform.ShipImageDblClick(Sender: TObject);
begin
if OpenPictureDlg.Execute then
   begin
   ShipImage.Picture.LoadFromFile(OpenPictureDlg.FileName);
   Ship.Image := ExtractFilename(OpenPictureDlg.FileName);
   end;
end;

procedure TMainform.SpeedButton1Click(Sender: TObject);
begin
if (RequirementList.Items.Count < 4)
and (RequirementEdit.Text <> '') then
   RequirementList.Items.Add(RequirementEdit.Text);
end;

procedure TMainform.SpeedButton2Click(Sender: TObject);
begin
if RequirementList.ItemIndex <> -1 then
   RequirementList.Items.Delete(RequirementList.ItemIndex);
end;

procedure TMainform.Speichern1Click(Sender: TObject);
begin
if SaveDlg.Execute then
   begin
   Save(SaveDlg.FileName);
   end;
end;

procedure TMainform.New;
begin
NameEdit.Text := '';
ShipImage.Canvas.FillRect(Rect(0, 0, ShipImage.Width, ShipImage.Height));
RequirementEdit.Text := '';
RequirementList.Items.Clear;
MoveAllowedCheckBox.Checked := True;
Needed_Iron.Caption := '0';
Needed_Voltage.Caption := '0';
Needed_Water.Caption := '0';
Needed_Hydrogen.Caption := '0';
Needed_Food.Caption := '0';
Produced_Iron.Caption := '0';
Produced_Voltage.Caption := '0';
Produced_Water.Caption := '0';
Produced_Hydrogen.Caption := '0';
Produced_Food.Caption := '0';
Used_Iron.Caption := '0';
Used_Voltage.Caption := '0';
Used_Water.Caption := '0';
Used_Hydrogen.Caption := '0';
Used_Food.Caption := '0';
end;

procedure TMainform.Load(Filename: String);
var i: Integer;
begin
if not FileExists(Filename) then
   exit;
AssignFile(ShipFile, Filename);
Reset(ShipFile);
Read(ShipFile, Ship);
CloseFile(ShipFile);

NameEdit.Text := Ship.Name;
if FileExists(Ship.Image) then
   begin
   ShipImage.Picture.LoadFromFile(Ship.Image);
//   ShipImage.AutoSize := True;
   Application.ProcessMessages;
   end;

RequirementList.Items.Clear;

AttackRangeEdit.Value := Ship.AttackRange;
DamageEdit.Value := Ship.Damage;
MaxFramesEdit.Value := Ship.MaxFrames[0];
MaxHitpointsEdit.Value := Ship.MaxHitPoints;
MaxSpeedEdit.Value := Ship.MaxSpeed;
MoveAllowedCheckBox.Checked := Ship.MoveAllowed;

for i := 0 to 3 do
    if Ship.Research_Needed[i] <> '' then
       RequirementList.Items.Add(Ship.Research_Needed[i]);

with Ship do
     begin
     Needed_Iron.Caption := IntToStr(Resources_Needed.Iron);
     Needed_Voltage.Caption := IntToStr(Resources_Needed.Voltage);
     Needed_Water.Caption := IntToStr(Resources_Needed.Unused);
     Needed_Hydrogen.Caption := IntToStr(Resources_Needed.Hydrogen);
     Needed_Food.Caption := IntToStr(Resources_Needed.Food);

     Produced_Iron.Caption := IntToStr(Resources_Produced.Iron);
     Produced_Voltage.Caption := IntToStr(Resources_Produced.Voltage);
     Produced_Water.Caption := IntToStr(Resources_Produced.Unused);
     Produced_Hydrogen.Caption := IntToStr(Resources_Produced.Hydrogen);
     Produced_Food.Caption := IntToStr(Resources_Produced.Food);

     Used_Iron.Caption := IntToStr(Resources_Used.Iron);
     Used_Voltage.Caption := IntToStr(Resources_Used.Voltage);
     Used_Water.Caption := IntToStr(Resources_Used.Unused);
     Used_Hydrogen.Caption := IntToStr(Resources_Used.Hydrogen);
     Used_Food.Caption := IntToStr(Resources_Used.Food);
     end;

Draw_Size;
end;

procedure TMainform.Save(Filename: String);
var i: Integer;
begin
Ship.InOrbit := '';
Ship.Name := NameEdit.Text;
Ship.AttackRange := AttackRangeEdit.Value;
Ship.Damage := DamageEdit.Value;
Ship.MaxFrames[0] := MaxFramesEdit.Value;
Ship.MaxHitPoints := MaxHitpointsEdit.Value;
Ship.MaxSpeed := MaxSpeedEdit.Value;
Ship.MoveAllowed := MoveAllowedCheckBox.Checked;
Ship.Visible := True;

for i := 0 to 3 do
    begin
    if i > RequirementList.Items.Count - 1 then
       Ship.Research_Needed[i] := ''
    else
       Ship.Research_Needed[i] := RequirementList.Items[i];
    end;

with Ship do
     begin
     Resources_Needed.Iron := StrToInt(Needed_Iron.Caption);
     Resources_Needed.Voltage := StrToInt(Needed_Voltage.Caption);
     Resources_Needed.Unused := StrToInt(Needed_Water.Caption);
     Resources_Needed.Hydrogen := StrToInt(Needed_Hydrogen.Caption);
     Resources_Needed.Food := StrToInt(Needed_Food.Caption);

     Resources_Produced.Iron := StrToInt(Produced_Iron.Caption);
     Resources_Produced.Voltage := StrToInt(Produced_Voltage.Caption);
     Resources_Produced.Unused := StrToInt(Produced_Water.Caption);
     Resources_Produced.Hydrogen := StrToInt(Produced_Hydrogen.Caption);
     Resources_Produced.Food := StrToInt(Produced_Food.Caption);

     Resources_Used.Iron := StrToInt(Used_Iron.Caption);
     Resources_Used.Voltage := StrToInt(Used_Voltage.Caption);
     Resources_Used.Unused := StrToInt(Used_Water.Caption);
     Resources_Used.Hydrogen := StrToInt(Used_Hydrogen.Caption);
     Resources_Used.Food := StrToInt(Used_Food.Caption);
     end;

AssignFile(ShipFile, Filename);
ReWrite(ShipFile);
Write(ShipFile, Ship);
CloseFile(ShipFile);
end;

procedure TMainform.LabelMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
begin
if Button = mbLeft then
   TLabel(Sender).Caption := IntToStr(StrToInt(TLabel(Sender).Caption) + 100);
if Button = mbRight then
   TLabel(Sender).Caption := IntToStr(StrToInt(TLabel(Sender).Caption) - 100);
end;

procedure TMainform.Draw_Size;
var x, y: Integer;
begin
if (ShipImage.Autosize) then
   begin
   ShipImage.AutoSize := False;
   ShipImage.Width := ShipImage.Width div 8;
   ShipImage.Height := ShipImage.Height div 8;
   end;
for y := 0 to 2 do
    for x  := 0 to 2 do
        begin
        if Ship.Size[x, y] then
           Image2.Canvas.Brush.Color := clRed
        else
           Image2.Canvas.Brush.Color := clBlack;
        Image2.Canvas.Rectangle(x * 48, y * 48, (x + 1) * 48, (y + 1) * 48)
        end;
end;

procedure TMainform.ShipImageMouseDown(Sender: TObject; Button: TMouseButton;
  Shift: TShiftState; X, Y: Integer);
begin
X := X div 48;
Y := Y div 48;
if Ship.Size[X, Y] then
   Ship.Size[X, Y] := False
else
   Ship.Size[X, Y] := True;
Draw_Size;
end;

end.

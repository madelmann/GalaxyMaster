unit UBuildings;

interface

uses
  Windows, Messages, SysUtils, Variants, Classes, Graphics, Controls, Forms,
  Dialogs, Menus, StdCtrls, ExtCtrls, ExtDlgs, Buttons, Spin;

Const
     FILENAME_LENGTH = 30;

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
                       Food     : Integer;                 // Nahrung
                       Hydrogen : Integer;                 // Wasserstoff
                       Iron     : Integer;                 // Eisen
                       Voltage  : Integer;                 // Strom
                       Unused   : Integer;                 // Wird derzeit nicht benutzt
                       end;

    TSize = Array[0..2, 0..2] of Boolean;

    TEntity = Object
              Name : String[FILENAME_LENGTH];
              end;

    TBuilding = Object(TEntity)
                Construction_Needed : TRequirement;                             //
                ExtendsEmpire       : Boolean;                                  // Wenn "true" wird das Einflussgebiet des Spielers vergrößert
                ExtendRadius        : Integer;                                  //
                Image               : String[FILENAME_LENGTH];                  //
                MaxProductionDuration : Integer;                                // Maximale Dauer bis das Gebäude Rohstoffe produziert
                Owner               : Integer;                                  // Spieler dem das Gebäude gehört
                ProductionDuration  : Integer;                                  // Dauer bis das Gebäude Rohstoffe produziert
                Resources_Needed    : TResourcePackage;                         // Resources needed to build
                Resources_Produced  : TResourcePackage;                         // Resources produced per hour
                Resources_Used      : TResourcePackage;                         // Resources needed per hour
                SendTransporter     : Boolean;                                  // Gibt an ob die Waren von einem Transportschiff abgeholt werden sollen
                Size                : TSize;                                    //
                Stage               : Integer;                                  // Ausbaustufe
                X, Y                : Integer;                                  // Position am Bildschirm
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
    Label1: TLabel;
    NameEdit: TEdit;
    OpenPictureDlg: TOpenPictureDialog;
    Label3: TLabel;
    RequirementList: TListBox;
    SpeedButton1: TSpeedButton;
    SpeedButton2: TSpeedButton;
    RequirementEdit: TEdit;
    GroupBox1: TGroupBox;
    Label4: TLabel;
    Label5: TLabel;
    Label6: TLabel;
    Label7: TLabel;
    Label8: TLabel;
    Label9: TLabel;
    Label10: TLabel;
    Needed_Iron: TLabel;
    Needed_Titan: TLabel;
    Needed_Water: TLabel;
    Needed_Hydrogen: TLabel;
    Produced_Iron: TLabel;
    Produced_Titan: TLabel;
    Produced_Water: TLabel;
    Produced_Hydrogen: TLabel;
    Used_Iron: TLabel;
    Used_Titan: TLabel;
    Used_Water: TLabel;
    Used_Hydrogen: TLabel;
    Label11: TLabel;
    Needed_Food: TLabel;
    Produced_Food: TLabel;
    Used_Food: TLabel;
    ExtendsEmpireCheckBox: TCheckBox;
    SendTransporterCheckBox: TCheckBox;
    ProductionDurationEdit: TSpinEdit;
    Label13: TLabel;
    Button1: TButton;
    procedure Button1Click(Sender: TObject);
    procedure SendTransporterCheckBoxClick(Sender: TObject);
    procedure FormCreate(Sender: TObject);
    procedure LabelMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure SpeedButton2Click(Sender: TObject);
    procedure SpeedButton1Click(Sender: TObject);
    procedure Speichern1Click(Sender: TObject);
    procedure ffnen1Click(Sender: TObject);
    procedure Neu1Click(Sender: TObject);
    procedure Beenden1Click(Sender: TObject);
    procedure ExtendsEmpireCheckBoxClick(Sender: TObject);
  private
    { Private-Deklarationen }
  public
    { Public-Deklarationen }
    sPathname    : String;
    Building     : TBuilding;
    BuildingFile : File of TBuilding;
    procedure New;
    procedure Load(Filename: String);
    procedure Save(Filename: String);
  end;

var
  Mainform: TMainform;

implementation

uses UBuildingsSizeForm;

{$R *.dfm}

procedure TMainform.Neu1Click(Sender: TObject);
begin
New;
end;

procedure TMainform.New;
begin
NameEdit.Text := '';
RequirementEdit.Text := '';
RequirementList.Items.Clear;
Needed_Iron.Caption := '0';
Needed_Titan.Caption := '0';
Needed_Water.Caption := '0';
Needed_Hydrogen.Caption := '0';
Needed_Food.Caption := '0';
Produced_Iron.Caption := '0';
Produced_Titan.Caption := '0';
Produced_Water.Caption := '0';
Produced_Hydrogen.Caption := '0';
Produced_Food.Caption := '0';
Used_Iron.Caption := '0';
Used_Titan.Caption := '0';
Used_Water.Caption := '0';
Used_Hydrogen.Caption := '0';
Used_Food.Caption := '0';
end;

procedure TMainform.ffnen1Click(Sender: TObject);
begin
if OpenDlg.Execute then
   begin
   New;
   Load(OpenDlg.FileName);
   end;
end;

procedure TMainform.Load(Filename: String);
var i: Integer;
begin
AssignFile(BuildingFile, Filename);
Reset(BuildingFile);
Read(BuildingFile, Building);
CloseFile(BuildingFile);

sPathname := ExtractFilePath(Filename);

NameEdit.Text := Building.Name;
// Nicht am Programmstart laden da SizeForm noch nicht inititalisiert!
//if FileExists(sPathname + Building.Image) then
//   SizeForm.GraficImage.Picture.LoadFromFile(sPathname + Building.Image);

ExtendsEmpireCheckBox.Checked := Building.ExtendsEmpire;
SendTransporterCheckBox.Checked := Building.SendTransporter;
ProductionDurationEdit.Value := Building.MaxProductionDuration;

RequirementList.Items.Clear;

for i := 0 to 3 do
    if Building.Construction_Needed[i] <> '' then
       RequirementList.Items.Add(Building.Construction_Needed[i]);

with Building do
     begin
     Needed_Iron.Caption := IntToStr(Resources_Needed.Iron);
     Needed_Titan.Caption := IntToStr(Resources_Needed.Voltage);
     Needed_Water.Caption := IntToStr(Resources_Needed.Unused);
     Needed_Hydrogen.Caption := IntToStr(Resources_Needed.Hydrogen);
     Needed_Food.Caption := IntToStr(Resources_Needed.Food);

     Produced_Iron.Caption := IntToStr(Resources_Produced.Iron);
     Produced_Titan.Caption := IntToStr(Resources_Produced.Voltage);
     Produced_Water.Caption := IntToStr(Resources_Produced.Unused);
     Produced_Hydrogen.Caption := IntToStr(Resources_Produced.Hydrogen);
     Produced_Food.Caption := IntToStr(Resources_Produced.Food);

     Used_Iron.Caption := IntToStr(Resources_Used.Iron);
     Used_Titan.Caption := IntToStr(Resources_Used.Voltage);
     Used_Water.Caption := IntToStr(Resources_Used.Unused);
     Used_Hydrogen.Caption := IntToStr(Resources_Used.Hydrogen);
     Used_Food.Caption := IntToStr(Resources_Used.Food);
     end;
end;

procedure TMainform.Save(Filename: String);
var i: Integer;
begin
Building.Name := NameEdit.Text;
for i := 0 to 3 do
    begin
    if i > RequirementList.Items.Count - 1 then
       Building.Construction_Needed[i] := ''
    else
       Building.Construction_Needed[i] := RequirementList.Items[i];
    end;

Building.MaxProductionDuration := ProductionDurationEdit.Value;

with Building do
     begin
     ExtendRadius := 7;
     Resources_Needed.Iron := StrToInt(Needed_Iron.Caption);
     Resources_Needed.Voltage := StrToInt(Needed_Titan.Caption);
     Resources_Needed.Unused := StrToInt(Needed_Water.Caption);
     Resources_Needed.Hydrogen := StrToInt(Needed_Hydrogen.Caption);
     Resources_Needed.Food := StrToInt(Needed_Food.Caption);

     Resources_Produced.Iron := StrToInt(Produced_Iron.Caption);
     Resources_Produced.Voltage := StrToInt(Produced_Titan.Caption);
     Resources_Produced.Unused := StrToInt(Produced_Water.Caption);
     Resources_Produced.Hydrogen := StrToInt(Produced_Hydrogen.Caption);
     Resources_Produced.Food := StrToInt(Produced_Food.Caption);

     Resources_Used.Iron := StrToInt(Used_Iron.Caption);
     Resources_Used.Voltage := StrToInt(Used_Titan.Caption);
     Resources_Used.Unused := StrToInt(Used_Water.Caption);
     Resources_Used.Hydrogen := StrToInt(Used_Hydrogen.Caption);
     Resources_Used.Food := StrToInt(Used_Food.Caption);
     end;

AssignFile(BuildingFile, Filename);
ReWrite(BuildingFile);
Write(BuildingFile, Building);
CloseFile(BuildingFile);

sPathname := ExtractFilePath(Filename);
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
   Save(SaveDlg.FileName);
end;

procedure TMainform.Beenden1Click(Sender: TObject);
begin
Close;
end;

procedure TMainform.LabelMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
begin
if Button = mbLeft then
   TLabel(Sender).Caption := IntToStr(StrToInt(TLabel(Sender).Caption) + 100);
if Button = mbRight then
   TLabel(Sender).Caption := IntToStr(StrToInt(TLabel(Sender).Caption) - 100);
end;

procedure TMainform.FormCreate(Sender: TObject);
begin
if ParamCount > 0 then
   begin
   Load(ParamStr(1));
   end;
end;

procedure TMainform.ExtendsEmpireCheckBoxClick(Sender: TObject);
begin
Building.ExtendsEmpire := ExtendsEmpireCheckBox.Checked;
end;

procedure TMainform.SendTransporterCheckBoxClick(Sender: TObject);
begin
Building.SendTransporter := SendTransporterCheckBox.Checked;
end;

procedure TMainform.Button1Click(Sender: TObject);
begin
if FileExists(sPathname + Building.Image) then
   SizeForm.GraficImage.Picture.LoadFromFile(sPathname + Building.Image);
SizeForm.Draw_Size;
SizeForm.ShowModal;
end;

end.

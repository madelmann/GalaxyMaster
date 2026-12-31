unit UPlanetTemplateEditor;

interface

uses
  Windows, Messages, SysUtils, Classes, Graphics, Controls, Forms, Dialogs,
  Menus, ExtDlgs, ExtCtrls, StdCtrls;

const
     AppTitle  = 'Planet Template Editor';
     BuildDate = '02.10.2006';
     FILENAME_LENGTH   = 30;

type
    TPlanetAttributes = Record
                        MaxFood     : Integer;
                        MinFood     : Integer;
                        MaxHydrogen : Integer;
                        MinHydrogen : Integer;
                        MaxIron     : Integer;
                        MinIron     : Integer;
                        MaxVoltage  : Integer;
                        MinVoltage  : Integer;
                        MaxUnused   : Integer;
                        MinUnused   : Integer;
                        end;

    TEntity = Object
              Name : String[FILENAME_LENGTH];
              end;

    TPlanet = Object(TEntity)
              PType        : String[FILENAME_LENGTH];                           // Sun, Desert planet, ect.
              PSize        : Word;                                              //
              PAttributes  : TPlanetAttributes;                                 //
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
    Info1: TMenuItem;
    PlanetImage: TImage;
    OpenPictureDlg: TOpenPictureDialog;
    Bevel1: TBevel;
    OpenDlg: TOpenDialog;
    SaveDlg: TSaveDialog;
    TypeComboBox: TComboBox;
    Label1: TLabel;
    Label2: TLabel;
    Label3: TLabel;
    Label4: TLabel;
    Label5: TLabel;
    MinFood: TLabel;
    MaxFood: TLabel;
    Label8: TLabel;
    MinHydrogen: TLabel;
    MaxHydrogen: TLabel;
    Label11: TLabel;
    MinIron: TLabel;
    MaxIron: TLabel;
    Label14: TLabel;
    MinVoltage: TLabel;
    MaxVoltage: TLabel;
    Label17: TLabel;
    MinUnused: TLabel;
    MaxUnused: TLabel;
    Label20: TLabel;
    SizeComboBox: TComboBox;
    procedure Beenden1Click(Sender: TObject);
    procedure Info1Click(Sender: TObject);
    procedure PlanetImageDblClick(Sender: TObject);
    procedure ItemMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure ffnen1Click(Sender: TObject);
    procedure Speichern1Click(Sender: TObject);
    procedure Neu1Click(Sender: TObject);
  private
    { Private declarations }
  public
    { Public declarations }
    Planet     : TPlanet;
    PlanetFile : File of TPlanet;
  end;

var
  Mainform: TMainform;

implementation

{$R *.DFM}

procedure TMainform.ItemMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
begin
if Button = mbLeft then
   begin
   TLabel(Sender).Caption := IntToStr(StrToInt(TLabel(Sender).Caption) + 1);
   end;
if Button = mbRight then
   begin
   TLabel(Sender).Caption := IntToStr(StrToInt(TLabel(Sender).Caption) - 1);
   end;
end;

procedure TMainform.Beenden1Click(Sender: TObject);
begin
Close;
end;

procedure TMainform.Info1Click(Sender: TObject);
begin
ShowMessage(AppTitle + #13 + 'Last Build: ' + #9 + BuildDate);
end;

procedure TMainform.PlanetImageDblClick(Sender: TObject);
begin
if OpenPictureDlg.Execute then
   begin
   PlanetImage.Picture.LoadFromFile(OpenPictureDlg.Filename);
   end;
end;

procedure TMainform.ffnen1Click(Sender: TObject);
begin
If OpenDlg.Execute then
   begin
   AssignFile(PlanetFile, OpenDlg.Filename);
   Reset(PlanetFile);
   Read(PlanetFile, Planet);
   CloseFile(PlanetFile);

   TypeComboBox.Text := Planet.PType;
   SizeComboBox.Text := IntToStr(Planet.PSize);
   MaxFood.Caption := IntToStr(Planet.PAttributes.MaxFood);
   MaxHydrogen.Caption := IntToStr(Planet.PAttributes.MaxHydrogen);
   MaxIron.Caption := IntToStr(Planet.PAttributes.MaxIron);
   MaxVoltage.Caption := IntToStr(Planet.PAttributes.MaxVoltage);
   MaxUnused.Caption := IntToStr(Planet.PAttributes.MaxUnused);
   MinFood.Caption := IntToStr(Planet.PAttributes.MinFood);
   MinHydrogen.Caption := IntToStr(Planet.PAttributes.MinHydrogen);
   MinIron.Caption := IntToStr(Planet.PAttributes.MinIron);
   MinVoltage.Caption := IntToStr(Planet.PAttributes.MinVoltage);
   MinUnused.Caption := IntToStr(Planet.PAttributes.MinUnused);
   end;
end;

procedure TMainform.Speichern1Click(Sender: TObject);
begin
If SaveDlg.Execute then
   begin
   Planet.PType := TypeComboBox.Text;
   Planet.PSize := StrToInt(SizeComboBox.Text);
   Planet.PAttributes.MaxFood := StrToInt(MaxFood.Caption);
   Planet.PAttributes.MaxHydrogen := StrToInt(MaxHydrogen.Caption);
   Planet.PAttributes.MaxIron := StrToInt(MaxIron.Caption);
   Planet.PAttributes.MaxVoltage := StrToInt(MaxVoltage.Caption);
   Planet.PAttributes.MaxUnused := StrToInt(MaxUnused.Caption);
   Planet.PAttributes.MinFood := StrToInt(MinFood.Caption);
   Planet.PAttributes.MinHydrogen := StrToInt(MinHydrogen.Caption);
   Planet.PAttributes.MinIron := StrToInt(MinIron.Caption);
   Planet.PAttributes.MinVoltage := StrToInt(MinVoltage.Caption);
   Planet.PAttributes.MinUnused := StrToInt(MinUnused.Caption);

   AssignFile(PlanetFile, SaveDlg.Filename);
   ReWrite(PlanetFile);
   Write(PlanetFile, Planet);
   CloseFile(PlanetFile);
   end;
end;

procedure TMainform.Neu1Click(Sender: TObject);
begin
TypeComboBox.ItemIndex := 0;
SizeComboBox.ItemIndex := SizeComboBox.Items.Count - 1;
MinFood.Caption := '100';
MaxFood.Caption := '100';
MinHydrogen.Caption := '100';
MaxHydrogen.Caption := '100';
MinIron.Caption := '100';
MaxIron.Caption := '100';
MinVoltage.Caption := '100';
MaxVoltage.Caption := '100';
MinUnused.Caption := '100';
MaxUnused.Caption := '100';
end;

end.

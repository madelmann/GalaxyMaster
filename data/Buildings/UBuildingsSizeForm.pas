unit UBuildingsSizeForm;

interface

uses
  Windows, Messages, SysUtils, Variants, Classes, Graphics, Controls, Forms,
  Dialogs, ExtCtrls, Menus;

type
  TSizeForm = class(TForm)
    GraficImage: TImage;
    SizeImage: TImage;
    PopupMenu1: TPopupMenu;
    Bild1: TMenuItem;
    procedure FormKeyDown(Sender: TObject; var Key: Word; Shift: TShiftState);
    procedure Bild1Click(Sender: TObject);
    procedure FormShow(Sender: TObject);
    procedure SizeImageMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
  private
    { Private-Deklarationen }
  public
    { Public-Deklarationen }
    procedure Draw_Size;
  end;

var
  SizeForm: TSizeForm;

implementation

uses UBuildings;

{$R *.dfm}

procedure TSizeForm.Draw_Size;
var x, y: Integer;
begin
for y := 0 to 2 do
    for x  := 0 to 2 do
        begin
        if Mainform.Building.Size[x, y] then
           SizeImage.Canvas.Brush.Color := clRed
        else
           SizeImage.Canvas.Brush.Color := clBlack;
        SizeImage.Canvas.Rectangle(x * 64, y * 64, (x + 1) * 64, (y + 1) * 64)
        end;
end;

procedure TSizeForm.SizeImageMouseDown(Sender: TObject; Button: TMouseButton;
  Shift: TShiftState; X, Y: Integer);
begin
X := X div 64;
Y := Y div 64;
if Mainform.Building.Size[X, Y] then
   Mainform.Building.Size[X, Y] := False
else
   Mainform.Building.Size[X, Y] := True;
Draw_Size;
end;

procedure TSizeForm.FormShow(Sender: TObject);
begin
if FileExists(Mainform.Building.Image) then
   GraficImage.Picture.LoadFromFile(Mainform.sPathname + Mainform.Building.Image);
end;

procedure TSizeForm.Bild1Click(Sender: TObject);
begin
if Mainform.OpenPictureDlg.Execute then
   begin
   GraficImage.Picture.LoadFromFile(Mainform.OpenPictureDlg.FileName);
   Mainform.Building.Image := ExtractFilename(Mainform.OpenPictureDlg.FileName);
   end;
end;

procedure TSizeForm.FormKeyDown(Sender: TObject; var Key: Word;
  Shift: TShiftState);
begin
case Key of
     VK_ESCAPE: Close;
end;
end;

end.

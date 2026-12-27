program Buildings;

uses
  Forms,
  UBuildings in 'UBuildings.pas' {Mainform},
  UBuildingsSizeForm in 'UBuildingsSizeForm.pas' {SizeForm};

{$R *.res}

begin
  Application.Initialize;
  Application.CreateForm(TMainform, Mainform);
  Application.CreateForm(TSizeForm, SizeForm);
  Application.Run;
end.

program PlanetmapEdit;

uses
  Forms,
  UPlanetmapEdit in 'UPlanetmapEdit.pas' {Mainform};

{$R *.RES}

begin
  Application.Initialize;
  Application.CreateForm(TMainform, Mainform);
  Application.Run;
end.

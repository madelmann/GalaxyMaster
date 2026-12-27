program PlanetEditor;

uses
  Forms,
  UPlanetTemplateEditor in 'UPlanetTemplateEditor.pas' {Mainform};

{$R *.RES}

begin
  Application.Initialize;
  Application.CreateForm(TMainform, Mainform);
  Application.Run;
end.

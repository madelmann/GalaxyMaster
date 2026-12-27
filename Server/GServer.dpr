program GServer;

uses
  Forms,
  UGServer in 'UGServer.pas' {Mainform};

{$R *.RES}

begin
  Application.Initialize;
  Application.Title := 'GServer';
  Application.CreateForm(TMainform, Mainform);
  Application.Run;
end.

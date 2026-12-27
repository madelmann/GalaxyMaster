program GM;

uses
  Forms,
  UGM in 'UGM.pas' {Mainform};

{$R *.RES}

begin
  Application.Initialize;
  Application.Title := 'Galaxy Master V2';
  Application.CreateForm(TMainform, Mainform);
  Application.Run;
end.

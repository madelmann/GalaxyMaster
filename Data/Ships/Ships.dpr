program Ships;

uses
  Forms,
  UShips in 'UShips.pas' {Mainform};

{$R *.res}

begin
  Application.Initialize;
  Application.CreateForm(TMainform, Mainform);
  Application.Run;
end.

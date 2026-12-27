unit UGServer;

interface

uses
  Windows, Messages, SysUtils, Classes, Graphics, Controls, Forms, Dialogs,
  DirectX, DXPlay, Menus, StdCtrls, ExtCtrls, Spin;

const
     AppTitle = 'Galaxy Master - Server';
     FILENAME_LENGTH = 30;

     // Game consts
     GALAXY_TILEWIDTH   = 120;
     GALAXY_TILEHEIGHT  =  60;
     GALAXY_DRAWTILEWIDTH   = 180;
     GALAXY_DRAWTILEHEIGHT  =  30;
     MAX_ANIMATIONS       =  5;
     MAX_BUILDITEMS       =  3;
     MAX_BUILDPROGRESSHEIGHT = 200;
     MAX_DOCKABLESHIPS    =  8;
     MAX_FRAMES_INTERFACE =  3;
     MAX_FRAMES_PLANET    = 18;
     MAX_INTERFACE_ITEMS  = 10;
     MAX_PLANETS          = 20;
     MAX_PLAYERS          =  4;
     MAX_TECHLEVEL        = 14;
     MODE_MOVE            =  0;
     MODE_BUILD_SHIP      =  1;
     MODE_BUILD_BUILDING  =  2;
     MODE_PASSABLE        =  3;
     PLANETMAPSIZE        = 48;
     TECHLEVEL_INITIAL    =  8;
     TECHTREE_BUILDINGS   : Array[1..MAX_TECHLEVEL] of String =
                           ('Kommandozentrale',    'Kraftwerk',    'Erzmine',            'Bohrturm',
                            'Wohnhaus',            'Farm',         'Lagerhalle',         'Barracke',
                            'KleineSchiffsfabrik', 'Radarstation', 'GroßeSchiffsfabrik', 'StarPort',
                            '', '');
     TILESIZE             = 64;
     
     // NetWork Messages - Begin
     DX_SERVERID                =    0;
     DX_CHATMESSAGE             =   10;
     DX_MAXPLAYERS              =   20;
     DX_PLAYERCOUNT             =   30;
     DX_STARTGAME               =   50;
     DX_REQUEST_ALLINFO         =  100;
     DX_WAITFORPLAYERS          =  110;
     DX_PLAYERINDEX             =  120;
     DX_PLAYERHOME              =  130;

     DX_GALAXY_PLANET_INDEX     =  200;
     DX_GALAXY_PLANET_TYPE      =  201;
     DX_GALAXY_PLANET_SIZE      =  202;
     DX_GALAXY_PLANET_X         =  203;
     DX_GALAXY_PLANET_Y         =  204;

     DX_PLANET_DETAILS_REQUEST  =  210;
     DX_PLANET_DETAILS_ANSWER   =  211;

     DX_OUTPOST_CREATE          =  500;
     DX_OUTPOST_SELLAP_FOOD     =  511;  // sell; AP ... At Planet
     DX_OUTPOST_SELLAP_HYDROGEN =  512;
     DX_OUTPOST_SELLAP_IRON     =  513;
     DX_OUTPOST_SELLAP_4        =  514;
     DX_OUTPOST_SELLAP_5        =  515;
     DX_OUTPOST_BUYAP_FOOD      =  516;  // buy
     DX_OUTPOST_BUYAP_HYDROGEN  =  517;
     DX_OUTPOST_BUYAP_IRON      =  518;
     DX_OUTPOST_BUYAP_4         =  519;
     DX_OUTPOST_BUYAP_5         =  520;

     DX_FLEET_CREATE_X_Y        =  600;  // bei SendMessage wird als Parameter die X und Y Koordinate als String getrennt mit '|' übertragen
     DX_FLEET_INDEX             =  610;
     DX_FLEET_POSITION_INDEX_X_Y=  611;
     DX_FLEET_MOVETO_INDEX_X_Y  =  612;
     DX_FLEET_ORBIT_INDEX_X_Y   =  613;

     DX_BUILDING_NEW            = 1000;  // Planet | FromPlayer | Building | X | Y
     DX_BUILDINGS_REQUEST       = 1010;  // Planet | FromPlayer
     DX_BUILDINGS_ANSWER        = 1020;  // Planet | FromPlayer | Building | X | Y

     DX_SHIP_NEW                = 2000;  // Planet | FromPlayer | Ship | X | Y
     DX_SHIP_REQUEST            = 2010;  // Planet | FromPlayer
     DX_SHIP_ANSWER             = 2020;  // Planet | FromPlayer | Ship | X | Y
     // NetWork Messages - End
     
     SCREENSIZE         = 1000;
     PLANETFREESPACE    = 300;
     FOLDER_DATA       = 'Data\';

type
    TDXMessage = Record
                 MsgType : DWORD;  {  MessageType is absolutely necessary.  }
                 Len     : Integer;
                 C       : array[0..0] of Char;
                 end;

    TCoord = Record
             Hours   : Integer;
             Minutes : Integer;
             Seconds : Integer;
             end;

    TCoord3D = Record
               X, Y, Z: Integer;
               end;

    TPoint = Record
             X, Y: Integer;
             end;

    TPointSingle = Record
                   X, Y: Single;
                   end;

    TResourcePackage = Object
                       Food     : Integer;                 // Nahrung
                       Hydrogen : Integer;                 // Wasserstoff
                       Iron     : Integer;                 // Eisen
                       Voltage  : Integer;                 // Strom
                       Unused   : Integer;                 // Wird derzeit nicht benutzt
                       end;

    TRequirement = Array[0..3] of String[FILENAME_LENGTH];

    PRequest = ^TRequest;
    TRequest = Record
               From    : LongInt;
               Galaxy  : Integer;
               Planet  : Integer;
               tmpInt1 : Integer;
               tmpInt2 : Integer;
               tmpStr1 : String;
               tmpStr2 : String;
               end;


    PGameMessage = ^TGameMessage;
    TGameMessage = Record
                   ActionType : Word;
                   tmpInt     : Integer;
                   X, Y, Z    : Integer;
                   end;

    TSize = Array[0..2, 0..2] of Boolean;

    PShot = ^TShot;
    TShot = Record
            Dir   : Integer;
            DX,
            DY    : Real;
            Range : Integer;
            Source: Integer;
            Speed : Real;
            SType : Integer;
            X,
            Y     : Integer;
            end;

    TEntity = Object
              Name : String[FILENAME_LENGTH];
              end;

    PShip = ^TShip;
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
            Stage              : Integer;                                       // Stage enthält im Moment den Index(Tag) des Schiffs; muss noch geändert werden
            Target             : Integer;                                       // Aktuelles Ziel (Standard: kein Ziel = -1)
            Visible            : Boolean;                                       // Aktuelle Sichtbarkeit des Schiffs
            X, Y               : Integer;                                       // Position am Bildschirm
            end;

    PBuilding = ^TBuilding;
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

    PGlobalBuildingItem = ^TGlobalBuildingItem;
    TGlobalBuildingItem = Object
                          PlanetIndex : Integer;
                          Building    : TBuilding;
                          end;

    POutpost = ^TOutpost;
    TOutpost = Object(TEntity)
               AttackRange        : Integer;                                    // Angriffsreichweite
               Building           : TBuilding;                                  // Gebäudedetails
               Damage             : Integer;                                    // Verursachter Schaden
               DockedShips        : Integer;                                    // Anzahl der Schiffe die am Aussenposten angedockt sind
               Frame              : Integer;                                    // Aktuelles Animationsbild
               MaxFrames          : Array[0..MAX_ANIMATIONS - 1] of Integer;    // Anzahl der Bilder pro Animation
               MaxHitPoints       : Integer;                                    // Maximale Trefferpunkte
               Messages           : TList;                                      // Nachrichtenliste
               Owner              : Integer;                                    // Spieler dem der Aussenposten gehört
               Position           : TCoord3D;                                   // Position im Weltall (fiktiv)
               Resources_Needed   : TResourcePackage;                           // Resources to buy
               Resources_ToSell   : TResourcePackage;                           // Resources to sell
               Size               : TSize;                                      // Größe des Aussenpostens in 48x48 Pixel
               Stage              : Integer;                                    // Stage enthält im Moment den Index(Tag) des Aussenpostens; muss noch geändert werden
               Target             : Integer;                                    // Aktuelles Ziel (Standard: kein Ziel = -1)
               Visible            : Boolean;                                    // Aktuelle Sichtbarkeit des Aussenpostens
               X, Y               : Integer;                                    // Position am Bildschirm
               end;

    PGlobalFleetItem = ^TGlobalFleetItem;
    TGlobalFleetItem = Object
                       CurrentPlanet     : Integer;
                       Dir               : Integer;
                       DockingPosition   : Integer;
                       Image             : String[FILENAME_LENGTH];
                       Index             : LongInt;
                       kxd               : Real;                                       // means: y = kx + d == Steigung
                       OrbitPos          : Integer;
                       Owner             : Integer;
                       Resources_Carried : TResourcePackage;
                       ShipCount         : Integer;
                       Speed             : Integer;
                       TargetPlanet      : Integer;
                       X, Y              : Real;
                       DX, DY            : Real;
                       NewX, NewY        : Integer;
//                       procedure         DockAtOutpost(PlanetIndex: Integer);
//                       procedure         GetResources(Food, Hydrogen, Iron, Voltage, Unused: Integer);
//                       procedure         Move;
//                       procedure         MoveTo(NX, NY: Integer; SendMessage: Boolean);
//                       procedure         Orbit;
//                       procedure         Orbit_Start;
//                       procedure         Remote_MoveTo(NX, NY: Integer);
//                       procedure         UnCoverPlanet;
                       end;

    TPlanetMapTile = Record
                     Empire        : Integer;
                     BaseImage     : Word;
                     ExtendedImage : Word;
                     Passable      : Boolean;
                     ShipIndex     : LongInt;
                     Tag           : Integer;
                     end;

    TPlanetMap = Record
                 Map : Array[0..PLANETMAPSIZE - 1, 0..PLANETMAPSIZE - 1] of TPlanetMapTile;
                 end;

    TPlanetTemplateAttributes = Record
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

    TPlanetTemplate = Object(TEntity)
                      PType        : String[FILENAME_LENGTH];                   // Sun, Desert planet, ect.
                      PSize        : Word;                                      //
                      PAttributes  : TPlanetTemplateAttributes;                 //
                      end;

    TPlanetAttributes = Record
                        Food     : Integer;                                     // Nahrung
                        Hydrogen : Integer;                                     // Wasserstoff
                        Iron     : Integer;                                     // Eisen
                        Voltage  : Integer;                                     // Strom
                        Unused   : Integer;                                     // Wird derzeit nicht benutzt
                        end;

    TPlanet = Object(TEntity)
              PAttributes        : TPlanetAttributes;                           //
              PDiscovered        : Boolean;                                     // gibt an ob der Spieler den Planeten schon entdeckt hat
              POutpost           : TOutpost;                                    //
              PPropertyOf        : Integer;                                     //
              PSize              : Word;                                        //
              PType              : String[FILENAME_LENGTH];                     // Sun, Desert planet, ect.
              PX, PY             : Integer;                                     // Position on screen
              BuildMenuIndex     : Integer;                                     //
              iSelectedBuilding  : Integer;                                     //
              lBuildingList      : TList;                                       //
              lShipList          : TList;                                       //
              lShipSelectionList : TList;                                       //
              lShotList          : TList;                                       //
              Map                : TPlanetMap;                                  //
              Planet_StartX,                                                    //
              Planet_StartY,                                                    //
              ShipMenuIndex      : Integer;                                     //
              Visited            : Boolean;                                     //
              end;

    TPlayerPlanet = Object
                    BuildingList : TList;                                       //
                    ShipList     : TList;                                       //
                    end;

    TPlayer = Object(TEntity)
              ActualBuild     : TList;                                          // Gebäude die gerade vom Spieler gebaut werden
              BuildingCount   : Integer;                                        // global building count
              Color           : Integer;                                        //
              Inhabitants     : Array[1..MAX_PLANETS] of LongInt;               //
              MaxInhabitants  : Array[1..MAX_PLANETS] of LongInt;               //
              Money           : Integer;                                        //
              ResearchList    : TStringList;                                    //
              ResourcesGlobal : TResourcePackage;                               //
              ResourcesLocal  : Array[0..MAX_PLANETS] of TResourcePackage;      // Resourcen des Spielers
              ShipCount       : Integer;                                        // global ship count
              StartPlanet     : Integer;                                        // 
              TechLevel       : Integer;                                        // Technologiestufe
              tmpInt          : Integer;                                        // temporärer Zwischenspeicher
              procedure       SubtractResources(Planet: Word; Subtract: TResourcePackage);
              end;


    TGame = Record
            iDiffuculty  : Integer;                                             // Schwierigkeitsgrad
            Planet       : Array[1..MAX_PLANETS] of TPlanet;                    //
            Player       : Array[1..MAX_PLAYERS] of TPlayer;                    //
            //PlayerPlanet : Array[1..MAX_PLANETS] of TPlayerPlanet;              //
            end;

type
  TMainform = class(TForm)
    MainMenu1: TMainMenu;
    Start1: TMenuItem;
    Close1: TMenuItem;
    DXPlay: TDXPlay;
    GroupBox1: TGroupBox;
    SessionName: TEdit;
    ProviderCboBox: TComboBox;
    ConDisconnectPanel: TPanel;
    GroupBox2: TGroupBox;
    Label1: TLabel;
    PlayerCboBox: TComboBox;
    ChatMessagePanel: TPanel;
    SendMessagePanel: TPanel;
    SendMessage_Edit: TEdit;
    SendMessage_Button: TButton;
    SentMessagesList: TListBox;
    Label2: TLabel;
    BuildingsCountLabel: TLabel;
    waitingCheckBox: TCheckBox;
    Label3: TLabel;
    PlayerCountEdit: TSpinEdit;
    Label4: TLabel;
    ShipsCountLabel: TLabel;
    procedure Start1Click(Sender: TObject);
    procedure Close1Click(Sender: TObject);
    procedure FormCreate(Sender: TObject);
    procedure FormClose(Sender: TObject; var Action: TCloseAction);
    procedure DXPlayAddPlayer(Sender: TObject; Player: TDXPlayPlayer);
    procedure DXPlayDeletePlayer(Sender: TObject; Player: TDXPlayPlayer);
    procedure DXPlaySessionLost(Sender: TObject);
    procedure DXPlayMessage(Sender: TObject; From: TDXPlayPlayer;
      Data: Pointer; DataSize: Integer);
    procedure SendMessage_ButtonClick(Sender: TObject);
    procedure PlayerCboBoxChange(Sender: TObject);
  private
    { Private declarations }
  public
    { Public declarations }
    PlayerList         : TList;
    sPathname          : String;
    sGalaxyFilename    : String;
//    Galaxy             : TGalaxy;
//    GalaxyFile         : File of TGalaxy;
    Game              : TGame;
    GameFile          : File of TGame;
    PlanetTemplate    : TPlanetTemplate;
    PlanetTemplateFile: File of TPlanetTemplate;
    PlanetMap         : TPlanetMap;
    PlanetMapFile     : File of TPlanetMap;
    tmpBuilding       : TBuilding;
    tmpBuildingFile   : File of TBuilding;
    tmpShip           : TShip;
    tmpShipFile       : File of TShip;
//    Planet            : Array[1..MAX_PLANETS] of TPlanet;
    procedure          Connect;
    procedure          Disconnect;
    function           PlanetPos(X, Y: Integer): Boolean;
    function           PlanetTemplate_Load(Filename: String): TPlanetTemplate;
    procedure          Galaxy_Random;
    procedure          Galaxy_Distribute(ToPlayer: Integer);

    procedure Game_Building_Create(iPlanet, iPlayer, iBuilding, X, Y: Integer);
    procedure Game_Ship_Create(iPlanet, iPlayer, X, Y: Integer; Ship: String);

    function  Net_ParseDXMessage(Message: String): TStringList;
    procedure Net_SendMessage(MsgId, ToID: LongInt; MsgText: String);

    procedure Server_Init;
  end;

var
  Mainform: TMainform;

implementation

{$R *.DFM}

procedure TPlayer.SubtractResources(Planet: Word; Subtract: TResourcePackage);
begin
// global Resources
ResourcesGlobal.Food := ResourcesGlobal.Food - Subtract.Food;
ResourcesGlobal.Hydrogen := ResourcesGlobal.Hydrogen - Subtract.Hydrogen;
ResourcesGlobal.Iron := ResourcesGlobal.Iron - Subtract.Iron;
//ResourcesGlobal.Voltage := ResourcesGlobal.Voltage - Subtract.Voltage;
ResourcesGlobal.Unused := ResourcesGlobal.Unused - Subtract.Unused;
// actual Planet
ResourcesLocal[Planet].Food := ResourcesLocal[Planet].Food - Subtract.Food;
ResourcesLocal[Planet].Hydrogen := ResourcesLocal[Planet].Hydrogen - Subtract.Hydrogen;
ResourcesLocal[Planet].Iron := ResourcesLocal[Planet].Iron - Subtract.Iron;
//ResourcesLocal[Planet].Voltage := ResourcesLocal[Planet].Voltage - Subtract.Voltage;
ResourcesLocal[Planet].Unused := ResourcesLocal[Planet].Unused - Subtract.Unused;
end;

procedure TMainform.Server_Init;
var i, j: Integer;
    bOkay: Boolean;
begin
Galaxy_Random;

Game.Player[1].BuildingCount := 0;
Game.Player[1].ShipCount := 0;
Game.Player[1].StartPlanet := Random(MAX_PLANETS - 1) + 2;

i := 2;

repeat
Randomize;

Game.Player[i].BuildingCount := 0;
Game.Player[i].ShipCount := 0;

   repeat
   bOkay := true;

   Game.Player[i].StartPlanet := Random(MAX_PLANETS - 1) + 2;

   for j := 1 to i do
       if (j <> i) then
          begin
          if (Game.Player[j].StartPlanet = Game.Player[i].StartPlanet) then
             bOkay := false;
          end;

   until (bOkay);

inc(i);
until (i > 4);
end;

function TMainform.PlanetPos(X, Y: Integer): Boolean;
var i: Integer;
begin
Result := False;

if  (Game.Planet[1].PX - PLANETFREESPACE < X)
and (Game.Planet[1].PX + PLANETFREESPACE > X)
and (Game.Planet[1].PY - PLANETFREESPACE < Y)
and (Game.Planet[1].PY + PLANETFREESPACE > Y) then
    exit;

for i := 2 to MAX_PLANETS do
    if (Game.Planet[i].PX <> 0)
    and (Game.Planet[i].PY <> 0) then
        begin
        if  (Game.Planet[i].PX - PLANETFREESPACE < X)
        and (Game.Planet[i].PX + PLANETFREESPACE > X)
        and (Game.Planet[i].PY - PLANETFREESPACE < Y)
        and (Game.Planet[i].PY + PLANETFREESPACE > Y) then
          begin
          exit;
          end;
        end;

Result := True;
end;

function TMainform.PlanetTemplate_Load(Filename: String): TPlanetTemplate;
begin
Filename := ChangeFileExt(sPathname + '..\' + FOLDER_DATA + Filename, '.pla');
AssignFile(PlanetTemplateFile, Filename);
Reset(PlanetTemplateFile);
Read(PlanetTemplateFile, PlanetTemplate);
CloseFile(PlanetTemplateFile);
Result := PlanetTemplate;
end;

procedure TMainform.Galaxy_Random;
var i : Integer;
    PT: TPlanetTemplate;
    rP: TPlanet;
    n : Integer;
begin
rp.Name := 'Superplanet';
rp.PSize := 1;
rp.PX := 0;
rp.PY := 0;
rp.PAttributes.Food := 150;
rp.PAttributes.Hydrogen := 150;
rp.PAttributes.Iron := 150;
rp.PAttributes.Voltage := 150;
rp.PAttributes.Unused := 150;
Game.Planet[1] := rP;
Randomize;
for i := 2 to MAX_PLANETS do
    begin
    rp.Name := 'Planet' + IntToStr(i);
    rp.PSize := Random(5) + 1;
    repeat
    n := Random(2);
    if n = 1 then
       n := -1
    else
       n := 1;
    rp.PX := Random(SCREENSIZE - 600 div 4) * n;
    n := Random(2);
    if n = 1 then
       n := -1
    else
       n := 1;
    rp.PY := Random(SCREENSIZE - 800 div 4) * n;
    until PlanetPos(rp.PX, rp.PY);
    PT := PlanetTemplate_Load('Earth');
    rp.PAttributes.Food := Random(PT.PAttributes.MaxFood - PT.PAttributes.MinFood) + PT.PAttributes.MinFood;
    rp.PAttributes.Hydrogen := Random(PT.PAttributes.MaxHydrogen - PT.PAttributes.MinHydrogen) + PT.PAttributes.MinHydrogen;
    rp.PAttributes.Iron := Random(PT.PAttributes.MaxIron - PT.PAttributes.MinIron) + PT.PAttributes.MinIron;
    rp.PAttributes.Voltage := Random(PT.PAttributes.MaxVoltage - PT.PAttributes.MinVoltage) + PT.PAttributes.MinVoltage;
    rp.PAttributes.Unused := Random(PT.PAttributes.MaxUnused -PT.PAttributes.MinUnused) + PT.PAttributes.MinUnused;
    rp.PPropertyOf := -1;
    Game.Planet[i] := rP;
    end;
end;

procedure TMainform.Galaxy_Distribute(ToPlayer: Integer);
var i: Integer;
begin
if (waitingCheckBox.Checked) then
   Net_SendMessage(DX_WAITFORPLAYERS, ToPlayer, '1');

Net_SendMessage(DX_PLAYERINDEX, ToPlayer, IntToStr(DXPlay.Players.Count - 1));
for i := 1 to MAX_PLANETS do
    begin
    Net_SendMessage(DX_GALAXY_PLANET_INDEX, ToPlayer, IntToStr(i));
    Net_SendMessage(DX_GALAXY_PLANET_TYPE, ToPlayer, Game.Planet[i].PType);
    Net_SendMessage(DX_GALAXY_PLANET_SIZE, ToPlayer, IntToStr(Game.Planet[i].PSize));
    Net_SendMessage(DX_GALAXY_PLANET_X, ToPlayer, IntToStr(Game.Planet[i].PX));
    Net_SendMessage(DX_GALAXY_PLANET_Y, ToPlayer, IntToStr(Game.Planet[i].PY));
    end;
end;

procedure TMainform.Connect;
begin
if (DXPlay.Opened) then
   exit;

ConDisconnectPanel.Caption := 'Connecting...';
ConDisconnectPanel.Visible := True;
ConDisconnectPanel.Update;
DXPlay.ProviderName := ProviderCboBox.Items[ProviderCboBox.ItemIndex];
DXPlay.Open2(True, SessionName.Text, 'GServer');
ConDisconnectPanel.Visible := False;
ConDisconnectPanel.Update;

PlayerCboBox.Items.Add('All');
PlayerCboBox.ItemIndex := 0;
PlayerList := TList.Create;

GroupBox2.Visible := True;
ChatMessagePanel.Visible := True;

Server_Init;

Mainform.Caption := AppTitle + ' - ' + DXPlay.SessionName + '[Players: 0]';
end;

procedure TMainform.Disconnect;
begin
if (not DXPlay.Opened) then
   exit;

PlayerCboBox.Items.Clear;
PlayerList.Free;

GroupBox2.Visible := False;
ChatMessagePanel.Visible := False;

Mainform.Caption := AppTitle;

ConDisconnectPanel.Caption := 'Disconnecting...';
ConDisconnectPanel.Visible := True;
ConDisconnectPanel.Update;
DXPlay.Close;
ConDisconnectPanel.Visible := False;
ConDisconnectPanel.Update;
end;

procedure TMainform.Start1Click(Sender: TObject);
begin
Connect;
end;

procedure TMainform.Close1Click(Sender: TObject);
begin
Disconnect;
end;

procedure TMainform.FormCreate(Sender: TObject);
begin
sPathname := ExtractFilePath(Application.EXEName);
ProviderCboBox.Items := DXPlay.Providers;
ProviderCboBox.ItemIndex := ProviderCboBox.Items.IndexOf('Internet TCP/IP Connection For DirectPlay');
if (ParamCount > 0) then
   begin
   if (LowerCase(ParamStr(1)) = 'service') then
      begin
      if (ParamCount > 1) then
         begin
         PlayerCountEdit.Value := StrToInt(ParamStr(2));
         waitingCheckBox.Checked := True;
         end;
      Mainform.WindowState := wsMinimized;
      Start1Click(Self);
      end;
   end;
end;

procedure TMainform.FormClose(Sender: TObject; var Action: TCloseAction);
begin
Disconnect;
Application.Terminate;
end;

procedure TMainform.DXPlayAddPlayer(Sender: TObject;
  Player: TDXPlayPlayer);
var i: Integer;
begin
Mainform.Caption := AppTitle + ' - ' + DXPlay.SessionName + '[Players: ' + IntToStr(DXPlay.Players.Count - 1) + ']';

if (Player.Index = 0) then
   exit;

PlayerCboBox.Items.Add(Player.Name);
PlayerCboBox.ItemIndex := Player.Index - 1;
Galaxy_Distribute(Player.ID);

if (DXPlay.Players.Count - 1 >= PlayerCountEdit.Value) then
   begin
   if (waitingCheckBox.Checked) then
      begin
      for i := 1 to DXPlay.Players.Count - 1 do
          Net_SendMessage(DX_PLAYERHOME, DXPlay.Players[i].ID, IntToStr(i) + '|' + IntToStr(i * 48) + '|' + IntToStr(i * 48));

      Net_SendMessage(DX_WAITFORPLAYERS, DPID_ALLPLAYERS, '0');
      end
   else
      begin
      Net_SendMessage(DX_PLAYERHOME, Player.ID, IntToStr(Player.Index) + '|' + IntToStr(Player.Index * 48) + '|' + IntToStr(Player.Index * 48));
      Net_SendMessage(DX_WAITFORPLAYERS, DPID_ALLPLAYERS, '0');
      Net_SendMessage(DX_STARTGAME, DPID_ALLPLAYERS, '');
      end;
   end;
end;

procedure TMainform.DXPlayDeletePlayer(Sender: TObject;
  Player: TDXPlayPlayer);
begin
Mainform.Caption := AppTitle + ' - ' + DXPlay.SessionName + '[Players: ' + IntToStr(DXPlay.Players.Count - 1) + ']';
PlayerCboBox.Items.Delete(Player.Index);
PlayerCboBox.ItemIndex := 0;
end;

procedure TMainform.DXPlaySessionLost(Sender: TObject);
begin
MessageDlg('Session lost!', mtError, [mbOK], 0);
end;

procedure TMainform.DXPlayMessage(Sender: TObject; From: TDXPlayPlayer;
  Data: Pointer; DataSize: Integer);
var s         : String;
    tmpInt    : Integer;
    tmpStrLst : TStringList;
begin
case DXPlayMessageType(Data) of
     DX_CHATMESSAGE : begin
                      if TDXMessage(Data^).Len <= 0 then
                         s := ''
                      else
                         begin
                         SetLength(s, TDXMessage(Data^).Len);
                         StrLCopy(PChar(s), @TDXMessage(Data^).c, Length(s));

                         SentMessagesList.Items.Add(From.Name + ': ' + s);
                         end;
                      end;
     DX_PLAYERCOUNT : begin
                      if TDXMessage(Data^).Len <= 0 then
                         exit;
                      SetLength(s, TDXMessage(Data^).Len);
                      StrLCopy(PChar(s), @TDXMessage(Data^).c, Length(s));

                      SentMessagesList.Items.Add('DX_PLAYERCOUNT(' + From.Name + '): ' + IntToStr(DXPlay.Players.Count - 1));
                      end;
     DX_PLANET_DETAILS_REQUEST : begin
                                 if TDXMessage(Data^).Len <= 0 then
                                    exit;
                                 SetLength(s, TDXMessage(Data^).Len);
                                 StrLCopy(PChar(s), @TDXMessage(Data^).c, Length(s));

                                 tmpInt := StrToInt(s);
                                 Net_SendMessage(DX_PLANET_DETAILS_ANSWER, From.ID,
                                                 s + '|'
                                                   + IntToStr(Game.Planet[tmpInt].PAttributes.Food)     + '|'
                                                   + IntToStr(Game.Planet[tmpInt].PAttributes.Hydrogen) + '|'
                                                   + IntToStr(Game.Planet[tmpInt].PAttributes.Iron)     + '|'
                                                   + IntToStr(Game.Planet[tmpInt].PAttributes.Voltage)  + '|'
                                                   + IntToStr(Game.Planet[tmpInt].PAttributes.Unused));
                                 end;
     DX_BUILDING_NEW: begin
                      if (TDXMessage(Data^).Len <= 0) then
                         exit;
                      SetLength(s, TDXMessage(Data^).Len);
                      StrLCopy(PChar(s), @TDXMessage(Data^).c, Length(s));

                      tmpStrLst := Net_ParseDXMessage(s);
                      Game_Building_Create(StrToInt(tmpStrLst[0]), StrToInt(tmpStrLst[1]), StrToInt(tmpStrLst[2]), StrToInt(tmpStrLst[3]), StrToInt(tmpStrLst[4]));
                      end;
     DX_SHIP_NEW : begin
                   if (TDXMessage(Data^).Len <= 0) then
                      exit;
                   SetLength(s, TDXMessage(Data^).Len);
                   StrLCopy(PChar(s), @TDXMessage(Data^).c, Length(s));

                   tmpStrLst := Net_ParseDXMessage(s);
                   Game_Ship_Create(StrToInt(tmpStrLst[0]), StrToInt(tmpStrLst[1]), StrToInt(tmpStrLst[2]), StrToInt(tmpStrLst[3]), tmpStrLst[4]);
                   end;
end;
end;


////////////////////////////////////////////////////////////////////////////////
///////////////////////////// Game Code - Begin ////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

procedure TMainform.Game_Building_Create(iPlanet, iPlayer, iBuilding, X, Y: Integer);
begin
if (Game.Planet[iPlanet].lBuildingList = nil) then
   begin
   Game.Planet[iPlanet].lBuildingList := TList.Create;
   Game.Player[iPlayer].ResourcesLocal[iPlanet] := Game.Player[iPlayer].ResourcesGlobal;
   end;

Game.Player[iPlayer].SubtractResources(iPlanet, tmpBuilding.Resources_Needed);
Game.Player[iPlayer].MaxInhabitants[iPlanet] := Game.Player[iPlayer].MaxInhabitants[iPlanet] + tmpBuilding.Resources_Produced.Food;
Game.Player[iPlayer].Inhabitants[iPlanet] := Game.Player[iPlayer].Inhabitants[iPlanet] + tmpBuilding.Resources_Produced.Food div 10;
Game.Player[iPlayer].ResourcesLocal[iPlanet].Voltage := 0;

inc(Game.Player[iPlayer].BuildingCount);
end;

procedure TMainform.Game_Ship_Create(iPlanet, iPlayer, X, Y: Integer; Ship: String);
var p : PShip;
    u, v: Integer;
begin
if (Game.Planet[iPlanet].lShipList = nil) then
   Game.Planet[iPlanet].lShipList := TList.Create;

if (Ship = '') then
   exit;

inc(Game.Player[iPlayer].ShipCount);
end;

////////////////////////////////////////////////////////////////////////////////
///////////////////////////// Game Code - End //////////////////////////////////
////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////
///////////////////////////// Network Code - Begin /////////////////////////////
////////////////////////////////////////////////////////////////////////////////

function TMainform.Net_ParseDXMessage(Message: String): TStringList;
var i: Integer;
    s: String;
begin
Result := TStringList.Create;

if (Message = '') then
   exit;

i := 0;
s := '';

repeat
inc(i);
if (Message[i] <> '|') then
   begin
   s := s + Message[i];
   end
else
   begin
   Result.Add(s);
   s := '';
   end;
until (i >= Length(Message));
Result.Add(s);
end;

procedure TMainform.Net_SendMessage(MsgId, ToID: LongInt; MsgText: String);
var
  Msg: ^TDXMessage;
  MsgSize: Integer;
begin
MsgSize := SizeOf(TDXMessage) + Length(MsgText);
GetMem(Msg, MsgSize);
try
   Msg.MsgType := MsgId;
   Msg.Len := Length(MsgText);
   StrLCopy(@Msg^.c, PChar(MsgText), Length(MsgText));
   {  The message is sent all.  }
   DXPlay.SendMessage(ToID, Msg, MsgSize);
   {  The message is sent also to me.  }
//   DXPlay.SendMessage(DXPlay.LocalPlayer.ID, Msg, MsgSize);
finally
   FreeMem(Msg);
end;
end;

////////////////////////////////////////////////////////////////////////////////
///////////////////////////// Network Code - End ///////////////////////////////
////////////////////////////////////////////////////////////////////////////////


procedure TMainform.SendMessage_ButtonClick(Sender: TObject);
begin
if (PlayerCboBox.ItemIndex = 0) then
   Net_SendMessage(DX_CHATMESSAGE, DPID_ALLPLAYERS, SendMessage_Edit.Text)
else
   Net_SendMessage(DX_CHATMESSAGE, DXPlay.Players.Players[PlayerCboBox.ItemIndex].ID, SendMessage_Edit.Text);

SendMessage_Edit.Text := '';
end;

procedure TMainform.PlayerCboBoxChange(Sender: TObject);
begin
if (PlayerCboBox.ItemIndex = 0) then
   exit;

BuildingsCountLabel.Caption := IntToStr(Game.Player[PlayerCboBox.ItemIndex].BuildingCount);
ShipsCountLabel.Caption := IntToStr(Game.Player[PlayerCboBox.ItemIndex].ShipCount);
end;

end.

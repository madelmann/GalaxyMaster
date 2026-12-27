unit UGM;

interface

uses
  Windows, Messages, SysUtils, Classes, Graphics, Controls, Forms, Dialogs,
  ExtCtrls, StdCtrls, DXDraws, DXInput, Buttons, WinSock, DXPlay, MPlayer,
  Spin, MultiImage, DirectX, IE3HyperLink;

Const
     APPTITLE           = 'Galaxy Master V2';
     FILENAME_LENGTH    = 30;
     FOLDER_BACKGROUNDS = 'Backgrounds\';
     FOLDER_BUILDINGS   = 'Buildings\';
     FOLDER_DATA        = 'Data\';
     FOLDER_GALAXYS     = 'Galaxys\';
     FOLDER_IMAGES      = 'Images\';
     FOLDER_INTERFACE   = 'Interface\';
     FOLDER_MOVIES      = 'Movies\';
     FOLDER_PLANETS     = 'Planets\';
     FOLDER_SHIPS       = 'Ships\';
     FOLDER_SURFACES    = 'Surfaces\';
     FILE_GALAXY        = 'GALAXY.GAL';
     SCREENSIZE         = 1000;
     TILESIZE           = 64;
     PLANETMAPSIZE      = 48;
     PLANETFREESPACE    = 300;
     ENERGY_GRAPHIC_WIDTH = 325;
     VIEW_GALAXY        =  0;
     VIEW_CENTERPLANET  =  1;
     VIEW_ORBIT_ZOOMIN  =  2;
     VIEW_ORBIT         =  3;
     VIEW_PLANET        =  4;
     VIEW_ORBIT_ZOOMOUT =  5;
     // interface modes
     SELECTION_GAME     =  0;
     SELECTION_MENU     =  1;
     SELECTION_OUTPOST  =  2;
     SELECTION_FLEET    =  3;
     SELECTION_BUILDING =  4;
     // Zoom mode
     ZOOM_IN            =   1;
     ZOOM_OUT           =  -1;
     ZOOM_MAX           =   2.0;
     ZOOM_NORMAL        =   1.0;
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

     TECHLEVEL_INITIAL    =  8;
     TECHTREE_BUILDINGS   : Array[1..MAX_TECHLEVEL] of String =
                           ('Kommandozentrale',    'Kraftwerk',    'Erzmine',            'Bohrturm',
                            'Wohnhaus',            'Farm',         'Lagerhalle',         'Barracke',
                            'KleineSchiffsfabrik', 'Radarstation', 'GroßeSchiffsfabrik', 'StarPort',
                            '', '');
     //
     TIMETO_ANIMATE           =   300;
     TIMETO_ANIMATE_INTERFACE =     4;
     TIMETO_ATTACK            =    60;
     TIMETO_BUILD             =   100;
     TIMETO_CHECKAUTOATTACK   =  1000;
     TIMETO_HARVEST           =   250;
     TIMETO_UPDATE            = 10000;                          // Nach x Millisekunden werden alle Rohstofffelder neue Rohstoffe abgeben
     TIMETO_MULTIUPDATE       =  3000;                          // Nach x Millisekunden werden alle mehrspielerrelevanten Informationen upgedatet
     // game consts - End
     // interfacelist consts - BEGIN
     INTERFACELIST_SELECTION   =  0;
     INTERFACELIST_HITPOINTS   =  1;
     INTERFACELIST_PASSABLE    =  2;
     INTERFACELIST_NOTPASSABLE =  3;
     INTERFACE_SHADOW          = 19;
     // interfacelist consts - END
     //Directions
     North                  =     0;
     NorthEast              =     1;
     East                   =     2;
     SouthEast              =     3;
     South                  =     4;
     SouthWest              =     5;
     West                   =     6;
     NorthWest              =     7;
     // GameState - Begin
     // Startzeile der jeweiligen Animation in der Bitmapdatei einer Einheit
     gsAttack               =     1;
     gsChangeDir            =     0;
     gsDying                =    -1;
     gsIdle                 =     0;
     gsHarvest              =     3;
     gsMove                 =     0;
     // GameState - End
     // GameMessages - Begin
     acGoTo                 =     0;
     acArrived              =     1;
     acHarvest              =     2;
     acHarvestFinished      =     3;
     acComeBack             =     4;
     // GameMessages - End
     // Mouse Cursor - Begin
     MC_NONE                = -1;
     MC_ATTACK              =  1;
     // Mouse Cursor - End
     // Difficulty - Begin
     DIFFICULTY_EASY        = 0;
     DIFFICULTY_NORMAL      = 1;
     DIFFICULTY_HARD        = 2;
     DIFFICULTY_PERCENTAGE : Array[0..2] of Real = (1.25, 1.0, 0.75);
     // Difficulty - End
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
            procedure          Animate;                                         //
            procedure          Attack(TargetShip: Integer);                     //
            procedure          AutoAttack;                                      //
            procedure          ChangeDir(DX, DY: Integer);                      //
            function           FindNearest(DX, DY: Integer): TPoint;
            procedure          Harvest;                                         //
            function           InRange(TargetX, TargetY, Range: Integer): Boolean; //
            procedure          Move;                                            //
            procedure          Move2;                                           //
            procedure          MoveTo(NX, NY: Integer);                         //
            procedure          ProcessMessages;                                 //
            procedure          Smooth(ax, ay: Integer);                         //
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
               procedure          Create(PlanetIndex: Integer);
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
              procedure Create;                                                 //
              procedure ProcessShots;                                           //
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
              procedure       Create;
              function        EnougthResources(Planet: Word; Subtract: TResourcePackage): Boolean;
              procedure       SubtractResources(Planet: Word; Subtract: TResourcePackage);
              end;


    TGame = Record
            iDiffuculty  : Integer;                                             // Schwierigkeitsgrad
            Planet       : Array[1..MAX_PLANETS] of TPlanet;                    //
            Player       : Array[1..MAX_PLAYERS] of TPlayer;                    //
            //PlayerPlanet : Array[1..MAX_PLANETS] of TPlayerPlanet;              //
            end;

  TMainform = class(TForm)
    MainMenu: TPanel;
    GamePanel: TPanel;
    MainMenu_Background: TImage;
    DXDraw: TDXDraw;
    DXInput: TDXInput;
    PlanetList: TDXImageList;
    InterfaceList: TDXImageList;
    MainMenu_Connection: TPanel;
    MainMenu_Connection_Connect: TLabel;
    MainMenu_Connection_LocalIPLabel: TLabel;
    MainMenu_Connection_Background: TImage;
    MainMenu_Connection_LocalIP: TLabel;
    MainMenu_Connection_ServerButton: TSpeedButton;
    MainMenu_Connection_ClientButton: TSpeedButton;
    MainMenu_Connection_Server: TPanel;
    MainMenu_Connection_Client: TPanel;
    MainMenu_Connection_Server_Background: TImage;
    MainMenu_Connection_Client_Background: TImage;
    MainMenu_Connection_Server_SessionNameLabel: TLabel;
    MainMenu_Connection_Server_SessionName: TEdit;
    MainMenu_Connection_Back: TLabel;
    MainMenu_Connection_Client_ServerIPLabel: TLabel;
    MainMenu_Connection_Client_ServerIP: TEdit;
    MainMenu_Connection_Client_SessionRefresh: TSpeedButton;
    MainMenu_Connection_Client_SessionListBox: TListBox;
    DXPlay: TDXPlay;
    MainMenu_Connection_ProviderComboBox: TComboBox;
    MainMenu_Connection_PlayerNameLabel: TLabel;
    MainMenu_Connection_PlayerName: TEdit;
    MainMenu_Connection_Server_MaxPlayerLabel: TLabel;
    MainMenu_Connection_Server_MaxPlayer: TComboBox;
    TerrainList: TDXImageList;
    BuildingList: TDXImageList;
    MovieTimer: TTimer;
    MoviePanel: TPanel;
    MediaPlayer: TMediaPlayer;
    GamePanel_InterfaceTop: TPanel;
    GamePanel_InterfaceLeft: TPanel;
    GamePanel_InterfaceRight: TPanel;
    GamePanel_InterfaceBottom: TPanel;
    GamePanel_Interface_Menu: TPanel;
    GamePanel_MenuItem1: TLabel;
    GamePanel_InterfaceTopLeft_Image: TImage;
    GamePanel_InterfaceLeft_Image: TImage;
    GamePanel_InterfaceMiniMap_Image: TImage;
    ShipList: TDXImageList;
    GamePanel_InterfaceBottomRight_Image: TImage;
    GamePanel_InterfaceBottomMiddle_Image: TImage;
    GamePanel_InterfaceBottom_Buildings: TPanel;
    GamePanel_InterfaceTopRight_Image: TImage;
    GamePanel_InterfaceBottomRegister_Image1: TImage;
    GamePanel_InterfaceBottomRegister_Image2: TImage;
    GamePanel_InterfaceBottomRegister_Image3: TImage;
    GamePanel_InterfaceBottom_Ships: TPanel;
    GamePanel_InterfaceBottomRegister_Label1: TLabel;
    GamePanel_InterfaceBottomRegister_Label2: TLabel;
    GamePanel_InterfaceBottomRegister_Label3: TLabel;
    GamePanel_InterfaceBottom_Research: TPanel;
    GamePanel_InterfaceBottom_Selection: TPanel;
    SpinEdit3: TSpinEdit;
    Label1: TLabel;
    WeaponList: TDXImageList;
    GamePanel_InterfaceBottom_Buildings_ScrollLeft: TMultiImage;
    GamePanel_InterfaceBottom_Ships_ScrollLeft: TMultiImage;
    GamePanel_InterfaceBottom_Ships_ScrollRight: TMultiImage;
    GamePanel_InterfaceBottom_Buildings_ScrollRight: TMultiImage;
    GamePanel_MenuItem3: TLabel;
    GamePanel_MenuItem2: TLabel;
    EmpireGrid: TCheckBox;
    PlanetMapGrid: TCheckBox;
    Interface_EnergieBar: TImage;
    Interface_EnergieBarBackground: TImage;
    MainMenu_Settings: TPanel;
    Label2: TLabel;
    MainMenu_Settings_Background: TImage;
    Label3: TLabel;
    Label4: TLabel;
    Label5: TLabel;
    GamePanel_InterfaceTopRight_Label_Iron: TLabel;
    GamePanel_InterfaceTopRight_Label_Hydrogen: TLabel;
    GamePanel_InterfaceTopRight_Label_Food: TLabel;
    MainMenu_Panel: TPanel;
    MainMenu_StartLabel: TLabel;
    MainMenu_SettingsLabel: TLabel;
    MainMenu_QuitLabel: TLabel;
    MainMenu_PanelBackground: TImage;
    MainMenu_Connection_WaitForPlayersLabel: TLabel;
    GamePanel_Interface_Menu_ReturnLabel: TIE3HyperLink;
    IE3HyperLink1: TIE3HyperLink;
    IE3HyperLink2: TIE3HyperLink;
    procedure FormCreate(Sender: TObject);
    procedure MainMenu_QuitLabelClick(Sender: TObject);
    procedure MainMenu_Connection_ConnectClick(Sender: TObject);
    procedure FormCloseQuery(Sender: TObject; var CanClose: Boolean);
    procedure DXDrawMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure DXDrawMouseMove(Sender: TObject; Shift: TShiftState; X,
      Y: Integer);
    procedure DXDrawMouseUp(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure MainMenu_StartLabelClick(Sender: TObject);
    procedure MainMenu_Connection_ServerButtonClick(Sender: TObject);
    procedure MainMenu_Connection_ClientButtonClick(Sender: TObject);
    procedure MainMenu_Connection_BackClick(Sender: TObject);
    procedure MainMenu_Connection_Client_SessionRefreshClick(
      Sender: TObject);
    procedure MainMenu_Connection_ProviderComboBoxChange(Sender: TObject);
    procedure DXPlayAddPlayer(Sender: TObject; Player: TDXPlayPlayer);
    procedure MainMenu_Connection_Client_SessionListBoxDblClick(
      Sender: TObject);
    procedure DXPlayMessage(Sender: TObject; From: TDXPlayPlayer;
      Data: Pointer; DataSize: Integer);
    procedure MoviePanel_DisplayClick(Sender: TObject);
    procedure MoviePanelClick(Sender: TObject);
    procedure MovieTimerTimer(Sender: TObject);
    procedure MoviePanelResize(Sender: TObject);
    procedure GamePanel_MenuItem1Click(Sender: TObject);
    procedure FormResize(Sender: TObject);
    procedure GamePanel_InterfaceBottomRegister_Image1Click(
      Sender: TObject);
    procedure GamePanel_InterfaceBottomRegister_Image2Click(
      Sender: TObject);
    procedure GamePanel_InterfaceBottomRegister_Image3Click(
      Sender: TObject);
    procedure SpinEdit3Change(Sender: TObject);
    procedure GamePanel_InterfaceBottom_Buildings_ScrollLeftMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure GamePanel_InterfaceBottom_Buildings_ScrollLeftMouseUp(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure GamePanel_InterfaceBottom_Buildings_ScrollRightMouseDown(
      Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
      Y: Integer);
    procedure GamePanel_InterfaceBottom_Buildings_ScrollRightMouseUp(
      Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
      Y: Integer);
    procedure GamePanel_InterfaceBottom_Ships_ScrollLeftMouseDown(
      Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
      Y: Integer);
    procedure GamePanel_InterfaceBottom_Ships_ScrollLeftMouseUp(
      Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
      Y: Integer);
    procedure GamePanel_InterfaceBottom_Ships_ScrollRightMouseDown(
      Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
      Y: Integer);
    procedure GamePanel_InterfaceBottom_Ships_ScrollRightMouseUp(
      Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
      Y: Integer);
    procedure GamePanel_MenuItem3Click(Sender: TObject);
    procedure FormKeyDown(Sender: TObject; var Key: Word;
      Shift: TShiftState);
    procedure Label2Click(Sender: TObject);
    procedure MainMenu_SettingsLabelClick(Sender: TObject);
    procedure MainMenuResize(Sender: TObject);
    procedure GamePanel_Interface_Menu_ReturnLabelClick(Sender: TObject);
    procedure IE3HyperLink2Click(Sender: TObject);
  private
    { Private declarations }
  public
    { Public declarations }
    sPathname           : String;
    bDebugMode,
    bDrawGrid,
    bGameRunning,
    bIsServer,
    bLeftMouseDown,
    bMiniMapMouseDown,
    bRightMouseDown,
    bShowMenu,
    bWindow             : Boolean;
    iElapsedTime        : Integer;
    iFramesPassed       : LongInt;
    iGameTime,
    iOldTime            : Double;
    iLocalPlayer,
    iViewMode,
    iMouseMode,
    iMenuIndex,
    iInterface_Frame_Mouse : Integer;
    iGalaxy_StartX,
    iGalaxy_StartY         : Integer;
    iPlanet_StartX,
    iPlanet_StartY,
    iMouseX,
    iMouseY,
    iLeftMouseX,
    iLeftMouseY,
    iMouseSX,
    iMouseSY          : Integer;
    iOrbitZoom        : Single;
    iZoomMode,
    iActivePlanet,
    Frames            : Integer;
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

    Interface_StartIndex : Integer;

    InterfaceItem_Border              : Array[0..MAX_INTERFACE_ITEMS] of TImage;
    InterfaceItem_Buildings           : Array[0..MAX_INTERFACE_ITEMS] of TImage;
    InterfaceItem_Ships               : Array[0..MAX_INTERFACE_ITEMS] of TImage;

    activeSelectionShip : Array[0..9] of TImage;
    activeSelectionHitPoints : Array[0..9] of TImage;

    activeInterfaceTab : TWinControl;

    Game_MoviePlayList : TStringList;

    procedure PlanetMouseDown(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure PlanetMouseMove(Sender: TObject; Shift: TShiftState; X,
      Y: Integer);
    procedure PlanetMouseUp(Sender: TObject; Button: TMouseButton;
      Shift: TShiftState; X, Y: Integer);
    procedure PlanetInterfaceItem_BuildingsClick(Sender: TObject);
    procedure PlanetInterfaceItem_ShipsClick(Sender: TObject);

    function  AllowBuild(X, Y: Integer; Size: TSize): Boolean;
    function  AnimateNextFrame(desiredFrameRate: Integer): Boolean;
    procedure ExtendEmpire(X, Y, Radius: Integer);
    procedure Graphics_Interface_Load;
    procedure Graphics_Load;
    function  Galaxy_PlanetPos(X, Y: Integer): Boolean;
    function  Galaxy_PlanetTemplate_Load(Filename: String): TPlanetTemplate;
    function  Galaxy_PlanetTypeString(Size: Integer): String;
    procedure Galaxy_Random;
    procedure Interface_Refresh_Buildings;
    procedure Interface_Refresh_Ships;
    function  MeetRequirements(NeededConstructions: TRequirement): Boolean;
    function  PlanetEmpty: TPlanetMap;
    function  LocalIP: string;
    procedure Session_Refresh;
    procedure TechTree_Build;
    procedure TechTree_Refresh;

    function  Game_Building_AtPos(X, Y: Integer): Integer;
    procedure Game_Building_Create(iPlanet, iPlayer, iBuilding, X, Y: Integer);
    function  Game_Building_Load(Filename: String): TBuilding;
    procedure Game_CalculateEnergie;
    procedure Game_Connect;
    procedure Game_Draw_Buildings(StartX, StartY: Integer);
    procedure Game_Draw_Units(StartX, StartY: Integer);
    procedure Game_Engine;
    procedure Game_Engine_Galaxy(StartX, StartY: Integer);
    procedure Game_Engine_Galaxy_MiniMapDraw;
    procedure Game_Engine_Planet(StartX, StartY: Integer);
    procedure Game_Engine_Planet_MiniMapDraw;
    procedure Game_GetInput;
    procedure Game_Planet_Goto(Index: Integer);
    procedure Game_Init;
    procedure Game_Load;
    procedure Game_PlanetMap_Load(Filename: String);
    procedure Game_PlanetMap_Save(Filename: String);
    procedure Game_MainLoop;
    procedure Game_Menu_Hide;
    procedure Game_Menu_Show;
    procedure Game_MovieAddToPlayList(Filename: String);
    procedure Game_MovieNext;
    procedure Game_MoviePlay;
    procedure Game_MovieStop;
    procedure Game_ProcessPlanets;
    procedure Game_ResizeInterface;
    procedure Game_Save;
    procedure Game_Select(X, Y: Integer);
    procedure Game_SelectionInterfaceBuild;
    procedure Game_Set_HomePlanet(Index: Integer);
    function  Game_Ship_AtPos(X, Y: Integer; UserSelect: Boolean): Integer;
    procedure Game_Ship_Create(iPlanet, iPlayer, X, Y: Integer; Ship: String);
    function  Game_Ship_Load(Filename: String): TShip;
    procedure Game_Ship_MultiSelect(X1, Y1, X2, Y2: Integer);
    procedure Game_Ships_Move(PlanetIndex: Integer);
    procedure Game_Start;
    procedure GameMessage_Raise(ActionType, PlanetIndex: Word; AffUnit: LongInt; X, Y, tmpInt: Integer);

    procedure Net_SendMessage(MsgId, ToID: LongInt; MsgText: String);
    function  Net_ParseDXMessage(Message: String): TStringList;
  end;

var
  Mainform: TMainform;

implementation

{$R *.DFM}

function TMainform.AllowBuild(X, Y: Integer; Size: TSize): Boolean;
var u, v      : Integer;
    ErrorCount: Integer;
    SizeCount : Integer;
begin
Result := False;
ErrorCount := 0;
SizeCount := 0;
for v := 0 to 2 do
    for u := 0 to 2 do
        if Size[u, v] then
           begin
           inc(SizeCount);
           if (PlanetMap.Map[X + u, Y + v].Passable) then
              begin
              if (PlanetMap.Map[X + u, Y + v].Empire = -1) then
                 inc(ErrorCount)
              else
                 if (PlanetMap.Map[X + u, Y + v].Empire <> iLocalPlayer) then
                    exit;
              end
           else
              exit;
           end;
if SizeCount - ErrorCount > 0 then
   begin
   if ErrorCount <= 2 then
      Result := True;
   end;
end;

procedure TMainform.ExtendEmpire(X, Y, Radius: Integer);
var dx, dy, i: Integer;
    tx, ty   : Integer;
begin
tx := 0;
ty := 0;
if (X - Radius < 0) then
   tx := Abs(X - Radius);
if (Y - Radius < 0) then
   ty := Abs(Y - Radius);
for dy := - Radius + tx to Radius do
    for dx := - Radius + ty to Radius do
        begin
        i := Round(sqrt(sqr(dx) + sqr(dy)) * TILESIZE) - 24;
        if (i div TILESIZE) <= Radius then
           PlanetMap.Map[X + dx, Y + dy].Empire := iLocalPlayer;
        end;
end;

procedure TMainform.FormCreate(Sender: TObject);
begin
sPathname := ExtractFilePath(Application.EXEName);
Game_MoviePlayList := TStringList.Create;


MainMenu_Connection.Color := clBlack;

if (ParamCount > 0) then
   begin
   if (LowerCase(ParamStr(1)) = '-debug') then
      begin
      bDebugMode := True;
      bWindow := True;
      end;
   if (LowerCase(ParamStr(1)) = '-interfacedemo') then
      begin
      bDebugMode := True;
      end;
   if (LowerCase(ParamStr(1)) = '-window') then
      begin
      bWindow := True;
      end;
   end;

MainMenu.BringToFront;

if (not bDebugMode) then
   begin
   if (not bWindow) then
      begin
      BorderStyle := bsNone;
      WindowState := wsMaximized;
      end;
   Game_MovieAddToPlayList('Logo.wmv');
   Game_MovieAddToPlayList('Intro.wmv');
   Game_MoviePlay;
   end;

Graphics_Load;

MainMenu_Connection_LocalIP.Caption := LocalIP;
MainMenu_Connection_ProviderComboBox.Items := DXPlay.Providers;
MainMenu_Connection_ProviderComboBox.ItemIndex := MainMenu_Connection_ProviderComboBox.Items.IndexOf('Internet TCP/IP Connection For DirectPlay');
MainMenu_Connection_Client_ServerIPLabel.Visible := True;
MainMenu_Connection_Client_ServerIP.Visible := True;
MainMenu_Connection_Client_ServerIP.Text := MainMenu_Connection_LocalIP.Caption;
end;

procedure TMainform.Graphics_Interface_Load;
begin
MainMenu_Background.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_BACKGROUNDS + 'Galaxy_big.bmp');
MainMenu_PanelBackground.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_BACKGROUNDS + 'Galaxy_big.bmp');
MainMenu_Connection_Background.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_BACKGROUNDS + 'Galaxy_big.bmp');
MainMenu_Connection_Server_Background.Picture := MainMenu_Connection_Background.Picture;
MainMenu_Connection_Client_Background.Picture := MainMenu_Connection_Background.Picture;
MainMenu_Settings_Background.Picture := MainMenu_Connection_Background.Picture;


GamePanel_InterfaceTopLeft_Image.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_top.bmp');
GamePanel_InterfaceTopRight_Image.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_topright.bmp');
GamePanel_InterfaceLeft_Image.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_left.bmp');
GamePanel_InterfaceMiniMap_Image.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_minimap.bmp');
GamePanel_InterfaceBottomMiddle_Image.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottommiddle.bmp');
GamePanel_InterfaceBottomRight_Image.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottomright.bmp');
GamePanel_InterfaceBottomRegister_Image1.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottomRegister_Image2.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottomRegister_Image3.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottom_Buildings_ScrollLeft.Filename1st := sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'button_left_normal.bmp';
GamePanel_InterfaceBottom_Buildings_ScrollLeft.Filename2nd := sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'button_left_hover.bmp';
GamePanel_InterfaceBottom_Buildings_ScrollLeft.UseImage := False;
GamePanel_InterfaceBottom_Buildings_ScrollRight.Filename1st := sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'button_right_normal.bmp';
GamePanel_InterfaceBottom_Buildings_ScrollRight.Filename2nd := sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'button_right_hover.bmp';
GamePanel_InterfaceBottom_Buildings_ScrollRight.UseImage := False;
GamePanel_InterfaceBottom_Ships_ScrollLeft.Filename1st := sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'button_left_normal.bmp';
GamePanel_InterfaceBottom_Ships_ScrollLeft.Filename2nd := sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'button_left_hover.bmp';
GamePanel_InterfaceBottom_Ships_ScrollLeft.UseImage := False;
GamePanel_InterfaceBottom_Ships_ScrollRight.Filename1st := sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'button_right_normal.bmp';
GamePanel_InterfaceBottom_Ships_ScrollRight.Filename2nd := sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'button_right_hover.bmp';
GamePanel_InterfaceBottom_Ships_ScrollRight.UseImage := False;


InterfaceList.Items.LoadFromFile(sPathname + FOLDER_DATA + 'interface.dxg');
PlanetList.Items.LoadFromFile(sPathname + FOLDER_DATA + 'Planets.dxg');
BuildingList.Items.LoadFromFile(sPathname + FOLDER_DATA + 'Buildings.dxg');
ShipList.Items.LoadFromFile(sPathname + FOLDER_DATA + 'Ships.dxg');
WeaponList.Items.LoadFromFile(sPathname + FOLDER_DATA + 'Weapons.dxg');
end;

procedure TMainform.Graphics_Load;
begin
Graphics_Interface_Load;
end;

function TMainform.Galaxy_PlanetTypeString(Size: Integer): String;
begin
case Size of
     1: Result := 'SUN';
     2: Result := 'GAS';
     3: Result := 'EARTH';
     4: Result := 'WATER';
     5: Result := 'DESERT';
end;
end;

function TMainform.Galaxy_PlanetPos(X, Y: Integer): Boolean;
var i: Integer;
begin
Result := False;

if (Game.Planet[1].PX - PLANETFREESPACE < X)
and (Game.Planet[1].PX + PLANETFREESPACE > X)
and (Game.Planet[1].PY - PLANETFREESPACE < Y)
and (Game.Planet[1].PY + PLANETFREESPACE > Y) then
    exit;

for i := 2 to MAX_PLANETS do
    if (Game.Planet[i].PX <> 0)
    and (Game.Planet[i].PY <> 0) then
        begin
        if (Game.Planet[i].PX - PLANETFREESPACE < X)
        and (Game.Planet[i].PX + PLANETFREESPACE > X)
        and (Game.Planet[i].PY - PLANETFREESPACE < Y)
        and (Game.Planet[i].PY + PLANETFREESPACE > Y) then
          begin
          exit;
          end;
        end;

Result := True;
end;

function TMainform.Galaxy_PlanetTemplate_Load(Filename: String): TPlanetTemplate;
begin
Filename := ChangeFileExt(sPathname + FOLDER_DATA + Filename, '.pla');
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
rp.PDiscovered := True;
rp.Name := 'Superplanet';
rp.PSize := 1;
rp.PType := Galaxy_PlanetTypeString(rp.PSize);
rp.PX := 0;
rp.PY := 0;
rp.PAttributes.Food := 150;
rp.PAttributes.Hydrogen := 150;
rp.PAttributes.Iron := 150;
rp.PAttributes.Voltage := 150;
rp.PAttributes.Unused := 150;
rp.Planet_StartX := 0;
rp.Planet_StartY := 0;
rp.BuildMenuIndex := -1;
rp.iSelectedBuilding := -1;
rp.ShipMenuIndex := -1;
rp.Visited := False;
Game.Planet[1] := rP;
Randomize;
for i := 2 to MAX_PLANETS do
    begin
    rp.PDiscovered := False;
    rp.Name := 'Game.Planet' + IntToStr(i);
    rp.PSize := Random(5) + 1;
    rp.PType := Galaxy_PlanetTypeString(rp.PSize);
    rp.Planet_StartX := 0;
    rp.Planet_StartY := 0;
    rp.Visited := False;
    repeat
    n := Random(2);
    if n = 1 then
       n := -1
    else
       n := 1;
    rp.PX := Random(SCREENSIZE - DXDraw.SurfaceWidth div 4) * n;
    n := Random(2);
    if n = 1 then
       n := -1
    else
       n := 1;
    rp.PY := Random(SCREENSIZE - DXDraw.SurfaceHeight div 4) * n;
    until Galaxy_PlanetPos(rp.PX, rp.PY);
    PT := Galaxy_PlanetTemplate_Load('Earth');
    rp.PAttributes.Food := Random(PT.PAttributes.MaxFood - PT.PAttributes.MinFood) + PT.PAttributes.MinFood;
    rp.PAttributes.Hydrogen := Random(PT.PAttributes.MaxHydrogen - PT.PAttributes.MinHydrogen) + PT.PAttributes.MinHydrogen;
    rp.PAttributes.Iron := Random(PT.PAttributes.MaxIron - PT.PAttributes.MinIron) + PT.PAttributes.MinIron;
    rp.PAttributes.Voltage := Random(PT.PAttributes.MaxVoltage - PT.PAttributes.MinVoltage) + PT.PAttributes.MinVoltage;
    rp.PAttributes.Unused := Random(PT.PAttributes.MaxUnused -PT.PAttributes.MinUnused) + PT.PAttributes.MinUnused;
    Game.Planet[i] := rP;
    end;
end;

procedure TMainform.Interface_Refresh_Buildings;
var i: Integer;
begin
for i := 0 to BuildingList.Items.Count - 1 do
    begin
    if (i < Interface_StartIndex)
    or (i > GamePanel_InterfaceBottom_Buildings.Tag + Interface_StartIndex - 1) then
       InterfaceItem_Buildings[i].Visible := False
    else
       InterfaceItem_Buildings[i].Visible := True;

    InterfaceItem_Buildings[i].Left := 51 + i * 100 - Interface_StartIndex * 100;
    end;
end;

procedure TMainform.Interface_Refresh_Ships;
var i: Integer;
begin
for i := 0 to ShipList.Items.Count - 1 do
    begin
    if (i < Interface_StartIndex)
    or (i > GamePanel_InterfaceBottom_Ships.Tag + Interface_StartIndex - 1) then
       InterfaceItem_Ships[i].Visible := False
    else
       InterfaceItem_Ships[i].Visible := True;

    InterfaceItem_Ships[i].Left := 51 + i * 100 - Interface_StartIndex * 100;
    end;
end;

function TMainform.MeetRequirements(NeededConstructions: TRequirement): Boolean;
var i: Integer;
begin
Result := False;
i := 0;
repeat
if (NeededConstructions[i] <> '') then
   if (Game.Player[iLocalPlayer].ResearchList.IndexOf(NeededConstructions[i]) = -1) then
      exit;
inc(i);
until i >= 3;
Result := True;
end;

function TMainform.PlanetEmpty: TPlanetMap;
var x, y: Integer;
begin
for y := 0 to PLANETMAPSIZE - 1 do
    for x := 0 to PLANETMAPSIZE - 1 do
        with Result.Map[x, y] do
             begin
             Empire := 0;
             BaseImage := 0;
             ExtendedImage := 0;
             Passable := True;
             ShipIndex := -1;
             Tag := -1;
             end;
end;

procedure TMainform.MainMenu_QuitLabelClick(Sender: TObject);
begin
Application.Terminate;
end;

procedure TMainform.MainMenu_Connection_ConnectClick(Sender: TObject);
begin
Game_Init;

if (bDebugMode) then
   begin
   Game_Start;
   exit;
   end;

Game_Connect;
end;

procedure TMainform.FormCloseQuery(Sender: TObject; var CanClose: Boolean);
begin
bGameRunning := False;
end;


////////////////////////////////////////////////////////////////////////////////
/////////////////////////////// Game - Begin ///////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

procedure TOutPost.Create(PlanetIndex: Integer);
begin
AttackRange := 0;
Damage := 0;
DockedShips := 0;
Frame := 0;
MaxHitPoints := 0;
Messages := TList.Create;
Owner := -1;
Stage := -1;
Target := -1;
Visible := False;
X := Mainform.Game.Planet[PlanetIndex].PX;
Y := Mainform.Game.Planet[PlanetIndex].PY;
end;

function TMainform.Game_Building_AtPos(X, Y: Integer): Integer;
begin
Result := PlanetMap.Map[X, Y].Tag;
end;

procedure TMainform.Game_Building_Create(iPlanet, iPlayer, iBuilding, X, Y: Integer);
var p: PBuilding;
    u, v: Integer;
begin
if (Game.Planet[iPlanet].lBuildingList = nil) then
   begin
   Game.Planet[iPlanet].lBuildingList := TList.Create;
   Game.Player[iPlayer].ResourcesLocal[iPlanet] := Game.Player[iPlayer].ResourcesGlobal;
   end;

tmpBuilding := Game_Building_Load(BuildingList.Items[iBuilding].Displayname);

if (iPlayer = iLocalPlayer) then
   begin
   if (not bDebugMode) then
      begin
      if (not Game.Player[iLocalPlayer].EnougthResources(iPlanet, tmpBuilding.Resources_Needed))
      or (not MeetRequirements(tmpBuilding.Construction_Needed)) then
         exit;
      end;
   end;

if (iPlayer = iLocalPlayer) then
   begin
   if (not tmpBuilding.ExtendsEmpire)
   and (not AllowBuild(X, Y, tmpBuilding.Size)) then
       exit;
   end;

GetMem(p, SizeOf(TBuilding));

if (iPlayer = iLocalPlayer) then
   begin
   if (Game.Player[iLocalPlayer].ResearchList.IndexOf(tmpBuilding.Name) = -1) then
      Game.Player[iLocalPlayer].ResearchList.Add(tmpBuilding.Name);
   end;

p^ := tmpBuilding;
p^.Owner := iLocalPlayer;
p^.ProductionDuration := p^.MaxProductionDuration;
p^.X := X;
p^.Y := Y;

Game.Planet[iPlanet].lBuildingList.Capacity := Game.Planet[iPlanet].lBuildingList.Count;
Game.Planet[iPlanet].lBuildingList.Add(p);

if (iPlayer = iLocalPlayer) then
   Game.Player[iLocalPlayer].SubtractResources(iPlanet, tmpBuilding.Resources_Needed);


for u := 0 to 2 do
    for v := 0 to 2 do
        if tmpBuilding.Size[u, v] then
           begin
           PlanetMap.Map[X + u, Y + v].Passable := False;
           PlanetMap.Map[X + u, Y + v].Tag := Game.Planet[iPlanet].lBuildingList.Count - 1;

           if (tmpBuilding.ExtendsEmpire) then
              ExtendEmpire(X + u, Y + v, tmpBuilding.ExtendRadius);
           end;

Game.Player[iPlayer].MaxInhabitants[iPlanet] := Game.Player[iPlayer].MaxInhabitants[iPlanet] + tmpBuilding.Resources_Produced.Food;
Game.Player[iPlayer].Inhabitants[iPlanet] := Game.Player[iPlayer].Inhabitants[iPlanet] + tmpBuilding.Resources_Produced.Food div 10;
Game.Player[iPlayer].ResourcesLocal[iPlanet].Voltage := 0;

if (iPlayer = iLocalPlayer) then
   begin
   if (tmpBuilding.SendTransporter) then
      begin
      Game_Ship_Create(iPlanet, iPlayer, PBuilding(Game.Planet[iPlanet].lBuildingList.Items[0]).X + 1, PBuilding(Game.Planet[iPlanet].lBuildingList.Items[0]).Y + 1, 'Transporter');
      p^.Stage := Game.Planet[iPlanet].lShipList.Count - 1;
      end;

      Game_CalculateEnergie;

      TechTree_Refresh;
   end;

if (iPlayer = iLocalPlayer) then
   begin
   Net_SendMessage(DX_BUILDING_NEW, DPID_ALLPLAYERS, IntToStr(iPlanet) + '|' + IntToStr(iLocalPlayer) + '|' + IntToStr(iBuilding) + '|' + IntToStr(X) + '|' + IntToStr(Y));
   end;
end;

function TMainform.Game_Building_Load(Filename: String): TBuilding;
var FName: String;
begin
FName := ChangeFileExt(sPathname + FOLDER_DATA + FOLDER_BUILDINGS + Filename, '.bld');
if not Fileexists(FName) then
   exit;

AssignFile(tmpBuildingFile, FName);
Reset(tmpBuildingFile);
Read(tmpBuildingFile, Result);
CloseFile(tmpBuildingFile);

//Result := tmpBuilding;
end;

procedure TMainform.Game_CalculateEnergie;
begin
Interface_EnergieBar.Canvas.Brush.Color := clWhite;
Interface_EnergieBar.Canvas.Rectangle(0, 0, Interface_EnergieBar.Width, Interface_EnergieBar.Height);
Interface_EnergieBar.Canvas.Brush.Color := clGreen;
Interface_EnergieBar.Canvas.Rectangle(Interface_EnergieBar.Width - Game.Player[iLocalPlayer].ResourcesLocal[iActivePlanet].Voltage div 10, 0, Interface_EnergieBar.Width, Interface_EnergieBar.Height);
Interface_EnergieBar.Hint := IntToStr(Game.Player[iLocalPlayer].ResourcesLocal[iActivePlanet].Voltage);
end;

procedure TMainform.Game_Connect;
begin
if (MainMenu_Connection_PlayerName.Text = '') then
   exit;

MainMenu_Connection_Connect.Caption := 'Loading...';
Application.ProcessMessages;

if (bIsServer) then
   begin
   DXPlay.ProviderName := MainMenu_Connection_ProviderComboBox.Text;
   DXPlay.MaxPlayers := StrToInt(MainMenu_Connection_Server_MaxPlayer.Text);
   
   DXPlay.TCPIPSetting.HostName := LocalIP;
   DXPlay.TCPIPSetting.Port := 1984;
   DXPlay.TCPIPSetting.Enabled := True;

   DXPlay.Open2(True, MainMenu_Connection_Server_SessionName.Text, MainMenu_Connection_PlayerName.Text);
   MainMenu_Connection_Connect.Enabled := False;
   MainMenu_Connection_WaitForPlayersLabel.Visible := True;
   end
else
   begin
   DXPlay.ProviderName := MainMenu_Connection_ProviderComboBox.Text;

   DXPlay.TCPIPSetting.HostName := MainMenu_Connection_Client_ServerIP.Text;
   DXPlay.TCPIPSetting.Port := 1984;
   DXPlay.TCPIPSetting.Enabled := True;

   DXPlay.Open2(False, MainMenu_Connection_Client_SessionListBox.Items[MainMenu_Connection_Client_SessionListBox.ItemIndex], MainMenu_Connection_PlayerName.Text);

   MainMenu_Connection_WaitForPlayersLabel.Visible := True;
   end;
end;

procedure TMainform.Game_Draw_Buildings(StartX, StartY: Integer);
var i      : Integer;
    tmpInt : Integer;
begin
case iViewMode of
     VIEW_GALAXY: begin
                  end;
     VIEW_PLANET: begin
                  if (Game.Planet[iActivePlanet].BuildMenuIndex <> -1) then
                     begin
                     BuildingList.Items[Game.Planet[iActivePlanet].BuildMenuIndex].Draw(DXDraw.Surface,
                                  -StartX + TILESIZE * iMouseX,
                                  -StartY + TILESIZE * iMouseY,
                                  0);
                     end;

                  if (Game.Planet[iActivePlanet].lBuildingList = nil) then
                     Game.Planet[iActivePlanet].lBuildingList := TList.Create;

                  if (Game.Planet[iActivePlanet].lBuildingList.Count <= 0) then
                     exit;

                  for i := 0 to Game.Planet[iActivePlanet].lBuildingList.Count - 1 do
                      begin
                      tmpInt := BuildingList.Items.IndexOf(PBuilding(Game.Planet[iActivePlanet].lBuildingList[i]).Name);
                      BuildingList.Items[tmpInt].Draw(DXDraw.Surface,
                                   -StartX + TILESIZE * PBuilding(Game.Planet[iActivePlanet].lBuildingList[i]).X,
                                   -StartY + TILESIZE * PBuilding(Game.Planet[iActivePlanet].lBuildingList[i]).Y,
                                   0);
                      if (Game.Planet[iActivePlanet].iSelectedBuilding = i) then
                         begin
                         InterfaceList.Items[INTERFACELIST_SELECTION].StretchDraw(DXDraw.Surface,
                                       Rect(PBuilding(Game.Planet[iActivePlanet].lBuildingList.Items[i]).X * TILESIZE - StartX,
                                            PBuilding(Game.Planet[iActivePlanet].lBuildingList.Items[i]).Y * TILESIZE - StartY,
                                            PBuilding(Game.Planet[iActivePlanet].lBuildingList.Items[i]).X * TILESIZE - StartX + BuildingList.Items[tmpInt].PatternWidth,
                                            PBuilding(Game.Planet[iActivePlanet].lBuildingList.Items[i]).Y * TILESIZE - StartY + BuildingList.Items[tmpInt].PatternHeight), 0);
                         InterfaceList.Items[INTERFACELIST_HITPOINTS].StretchDraw(DXDraw.Surface,
                                       Rect(PBuilding(Game.Planet[iActivePlanet].lBuildingList.Items[i]).X * TILESIZE - StartX,
                                            PBuilding(Game.Planet[iActivePlanet].lBuildingList.Items[i]).Y * TILESIZE - StartY - 6,
                                            PBuilding(Game.Planet[iActivePlanet].lBuildingList.Items[i]).X * TILESIZE - StartX + BuildingList.Items[tmpInt].PatternWidth + 2,
                                            PBuilding(Game.Planet[iActivePlanet].lBuildingList.Items[i]).Y * TILESIZE - StartY + 2), 0);
                         end;
                      end;
                  end;
end;
end;

procedure TMainform.Game_Draw_Units(StartX, StartY: Integer);
var i      : Integer;
    tmpInt : Integer;
begin
case iViewMode of
     VIEW_GALAXY: begin
                  end;
     VIEW_ORBIT: begin
                 end;
     VIEW_PLANET: begin
                  if (Game.Planet[iActivePlanet].lShipList = nil) then
                     Game.Planet[iActivePlanet].lShipList := TList.Create;
                  if (Game.Planet[iActivePlanet].lShipList.Count <= 0) then
                     exit;
                  for i := 0 to Game.Planet[iActivePlanet].lShipList.Count - 1 do
                      if (PShip(Game.Planet[iActivePlanet].lShipList[i]).Visible) then
                      begin
                      PShip(Game.Planet[iActivePlanet].lShipList[i]).Animate;
                      
                      tmpInt := ShipList.Items.IndexOf(PShip(Game.Planet[iActivePlanet].lShipList[i]).Name);

                      if (LowerCase(PShip(Game.Planet[iActivePlanet].lShipList[i]).Name) <> 'transporter') then
                         begin
                         ShipList.Items[tmpInt].Draw(DXDraw.Surface,
                                                  PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothX - StartX,
                                                  PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothY - StartY,
                                                  8 * PShip(Game.Planet[iActivePlanet].lShipList[i]).GameState + 8 * PShip(Game.Planet[iActivePlanet].lShipList[i]).Frame + PShip(Game.Planet[iActivePlanet].lShipList[i]).Dir);

                         InterfaceList.Items[3 + PShip(Game.Planet[iActivePlanet].lShipList[i]).Owner].Draw(DXDraw.Surface,
                                                  PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothX - StartX,
                                                  PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothY - StartY,
                                                  0);
                         end
                      else
                         begin
                         ShipList.Items[tmpInt].Draw(DXDraw.Surface,
                                                  PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothX - StartX,
                                                  PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothY - StartY,
                                                  PShip(Game.Planet[iActivePlanet].lShipList[i]).Dir);
                         end;

                      if  (Game.Planet[iActivePlanet].lShipSelectionList <> nil)
                      and (Game.Planet[iActivePlanet].lShipSelectionList.IndexOf(Pointer(i)) <> -1) then
                         begin
                         InterfaceList.Items[INTERFACELIST_SELECTION].StretchDraw(DXDraw.Surface,
                                       Rect(PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothX - StartX,
                                            PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothY - StartY,
                                            PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothX - StartX + ShipList.Items[tmpInt].PatternWidth,
                                            PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothY - StartY + ShipList.Items[tmpInt].PatternHeight), 0);
                         InterfaceList.Items[INTERFACELIST_HITPOINTS].StretchDraw(DXDraw.Surface,
                                       Rect(PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothX - StartX,
                                            PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothY - StartY,
                                            PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothX - StartX + ShipList.Items[tmpInt].PatternWidth,
                                            PShip(Game.Planet[iActivePlanet].lShipList[i]).SmoothY - StartY + InterfaceList.Items[INTERFACELIST_HITPOINTS].PatternHeight), 0);
                         end;
                      end;
                  end;
end;
end;

procedure TMainform.Game_Engine;
begin
case iViewMode of
     VIEW_GALAXY : begin
                   Game_Engine_Galaxy(iGalaxy_StartX, iGalaxy_StartY);
                   Game_Draw_Units(iGalaxy_StartX, iGalaxy_StartY);
                   Game_Engine_Galaxy_MiniMapDraw;
                   end;
     VIEW_PLANET : begin
                   Game_Engine_Planet(Game.Planet[iActivePlanet].Planet_StartX, Game.Planet[iActivePlanet].Planet_StartY);
                   Game_Draw_Buildings(Game.Planet[iActivePlanet].Planet_StartX, Game.Planet[iActivePlanet].Planet_StartY);
                   Game_Draw_Units(Game.Planet[iActivePlanet].Planet_StartX, Game.Planet[iActivePlanet].Planet_StartY);
                   Game_Engine_Planet_MiniMapDraw;
                   end;
end;
end;

procedure TMainform.Game_Engine_Galaxy(StartX, StartY: Integer);
var i, tmpInt: Integer;
    LoopX, LoopY : Integer;
    DX, DY       : Integer;
    r            : TRect;
begin
// zeichne Hintergrund
PlanetList.Items[0].Draw(DXDraw.Surface, -StartX - SCREENSIZE - 100, -StartY - SCREENSIZE - 100, 0);

// zeichne Planeten
for i := 1 to MAX_PLANETS do
    begin
    if (not Game.Planet[i].PDiscovered) then
       tmpInt := PlanetList.Items.IndexOf('Unknown')
    else
       tmpInt := Game.Planet[i].PSize;

    PlanetList.Items[tmpInt].StretchDraw(DXDraw.Surface,
                                         Rect(
                                         Round(Game.Planet[i].PX * iOrbitZoom - StartX * iOrbitZoom - PlanetList.Items[Game.Planet[i].PSize].PatternWidth * iOrbitZoom / 2),
                                         Round(Game.Planet[i].PY * iOrbitZoom - StartY * iOrbitZoom - PlanetList.Items[Game.Planet[i].PSize].PatternHeight * iOrbitZoom / 2),
                                         Round(Game.Planet[i].PX * iOrbitZoom - StartX * iOrbitZoom + PlanetList.Items[Game.Planet[i].PSize].PatternWidth * iOrbitZoom / 2),
                                         Round(Game.Planet[i].PY * iOrbitZoom - StartY * iOrbitZoom + PlanetList.Items[Game.Planet[i].PSize].PatternHeight * iOrbitZoom / 2)
                                         ), Frames);

    end;

// zeichne Raster
if (bDrawGrid) then
   begin
   DY := 0;

   for LoopY := 0 to 21 do
       begin
       if (LoopY mod 2 = 0) then
          DX := GALAXY_DRAWTILEWIDTH div 2
       else
          DX := 0;

       for LoopX := 0 to 4 do
           begin
           r.Left := (-StartX + DX + LoopX * GALAXY_DRAWTILEWIDTH);
           r.Top := (-StartY + DY);
           r.Right := r.Left + GALAXY_TILEWIDTH;
           r.Bottom := r.Top + GALAXY_TILEHEIGHT;

           InterfaceList.Items[0].StretchDraw(DXDraw.Surface, r, 0);
           end;

       inc(DY, GALAXY_DRAWTILEHEIGHT);
       end;
   end;
end;

procedure TMainform.Game_Engine_Galaxy_MiniMapDraw;
var i, tmpInt: Integer;
begin
// MiniMap Rahmen - BEGIN
// blauer Rand
DXDraw.Surface.FillRect(Rect(0, 0, 2 * (SCREENSIZE + 100) div 12, 2 * (SCREENSIZE + 100) div 12), 255);
// schwarze Füllung
DXDraw.Surface.FillRect(Rect(1, 1, 2 * (SCREENSIZE + 100) div 12 - 1, 2 * (SCREENSIZE + 100) div 12 - 1), clBlack);
// MiniMap Rahmen - END


// Sektoren - BEGIN
// blauer Rand
DXDraw.Surface.FillRect(Rect(0, 0, 2 * (SCREENSIZE + 100) div 12, (SCREENSIZE + 100) div 12), 255);
// schwarze Füllung
DXDraw.Surface.FillRect(Rect(1, 1, 2 * (SCREENSIZE + 100) div 12 - 1, (SCREENSIZE + 100) div 12 - 1), clBlack);

// blauer Rand
DXDraw.Surface.FillRect(Rect((SCREENSIZE + 100) div 12, 0, 2 * (SCREENSIZE + 100) div 12, (SCREENSIZE + 100) div 12), 255);
// schwarze Füllung
DXDraw.Surface.FillRect(Rect((SCREENSIZE + 100) div 12 + 1, 1, 2 * (SCREENSIZE + 100) div 12 - 1, (SCREENSIZE + 100) div 12 - 1), clBlack);
// blauer Rand
DXDraw.Surface.FillRect(Rect((SCREENSIZE + 100) div 12, (SCREENSIZE + 100) div 12 - 1, 2 * (SCREENSIZE + 100) div 12, 2 * (SCREENSIZE + 100) div 12), 255);
// schwarze Füllung
DXDraw.Surface.FillRect(Rect((SCREENSIZE + 100) div 12 + 1, (SCREENSIZE + 100) div 12, 2 * (SCREENSIZE + 100) div 12 - 1, 2 * (SCREENSIZE + 100) div 12 - 1), clBlack);
// Sektoren - END


// kleines Rechteck
if (iViewMode = VIEW_GALAXY) then
   begin
   DXDraw.Surface.FillRect(Rect((iGalaxy_StartX + SCREENSIZE + 100) div 12 - 1, (iGalaxy_StartY + SCREENSIZE + 100) div 12 - 1, (iGalaxy_StartX + SCREENSIZE + 100 + DXDraw.SurfaceWidth) div 12 + 1, (iGalaxy_StartY + SCREENSIZE + 100 + DXDraw.SurfaceHeight) div 12 + 1), clWhite);
   DXDraw.Surface.FillRect(Rect((iGalaxy_StartX + SCREENSIZE + 100) div 12, (iGalaxy_StartY + SCREENSIZE + 100) div 12, (iGalaxy_StartX + SCREENSIZE + 100 + DXDraw.SurfaceWidth) div 12, (iGalaxy_StartY + SCREENSIZE + 100 + DXDraw.SurfaceHeight) div 12), clBlack);
   end
else
   begin
   DXDraw.Surface.FillRect(Rect(Round((iGalaxy_StartX * iZoomMode + SCREENSIZE * iZoomMode + 100 * iZoomMode) div 12 - 1),
                                Round((iGalaxy_StartY * iZoomMode + SCREENSIZE * iZoomMode + 100 * iZoomMode) div 12 - 1),
                                Round((iGalaxy_StartX * iZoomMode + SCREENSIZE * iZoomMode + 100 * iZoomMode + DXDraw.SurfaceWidth * iZoomMode) div 12 + 1),
                                Round((iGalaxy_StartY * iZoomMode + SCREENSIZE * iZoomMode + 100 * iZoomMode + DXDraw.SurfaceHeight * iZoomMode) div 12 + 1)), 128);
   DXDraw.Surface.FillRect(Rect(Round((iGalaxy_StartX * iZoomMode + SCREENSIZE * iZoomMode + 100 * iZoomMode) div 12),
                                Round((iGalaxy_StartY * iZoomMode + SCREENSIZE * iZoomMode + 100 * iZoomMode) div 12),
                                Round((iGalaxy_StartX * iZoomMode + SCREENSIZE * iZoomMode + 100 * iZoomMode + DXDraw.SurfaceWidth * iZoomMode) div 12),
                                Round((iGalaxy_StartY * iZoomMode + SCREENSIZE * iZoomMode + 100 * iZoomMode + DXDraw.SurfaceHeight * iZoomMode) div 12)), 0);
   end;


// zeichne Planeten
for i := 1 to MAX_PLANETS do
    begin
    if (not Game.Planet[i].PDiscovered) then
       tmpInt := PlanetList.Items.IndexOf('Unknown')
    else
       tmpInt := Game.Planet[i].PSize;
    PlanetList.Items[tmpInt].StretchDraw(DXDraw.Surface, Rect(
                                         (Game.Planet[i].PX + SCREENSIZE + 100) div 12 - 6,
                                         (Game.Planet[i].PY + SCREENSIZE + 100) div 12 - 6,
                                         (Game.Planet[i].PX + SCREENSIZE + 100) div 12 + 6,
                                         (Game.Planet[i].PY + SCREENSIZE + 100) div 12 + 6), 0);
    end;


{
// Zeichne Flotten
if (lGlobalFleetList.Count > 0) then
   for i := 0 to lGlobalFleetList.Count - 1 do
       begin
       tmpInt := InterfaceList.Items.IndexOf('MiniMap_Galaxy_Player[' + IntToStr(PGlobalFleetItem(lGlobalFleetList[i]).Owner) + ']');
       InterfaceList.Items[tmpInt].Draw(DXDraw.Surface,
                                        Round(PGlobalFleetItem(lGlobalFleetList[i]).X / 12 + 89),
                                        Round(PGlobalFleetItem(lGlobalFleetList[i]).Y / 12 + 89),
                                        0);
       end;
}
end;

procedure TMainform.Game_Engine_Planet(StartX, StartY: Integer);
var LoopX, LoopY : Integer;
    tmpInt       : Integer;
begin
for LoopY := 0 to PLANETMAPSIZE - 1 do
    for LoopX := 0 to PLANETMAPSIZE - 1 do
        begin
        TerrainList.Items[0].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);

        tmpInt := PlanetMap.Map[LoopX, LoopY].BaseImage;
        if (tmpInt > 0) then
           TerrainList.Items[tmpInt].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);   // verändert

        tmpInt := PlanetMap.Map[LoopX, LoopY].ExtendedImage;
        if (tmpInt > 0) then
           TerrainList.Items[tmpInt].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);   // verändert

        if (PlanetMapGrid.Checked) then
           begin
           if (PlanetMap.Map[LoopX, LoopY].Passable) then
              InterfaceList.Items[INTERFACELIST_PASSABLE].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0)
           else
              InterfaceList.Items[INTERFACELIST_NOTPASSABLE].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);
           end;

        if (Game.Planet[iActivePlanet].BuildMenuIndex <> -1)
        or (EmpireGrid.Checked) then
           begin
           if (PlanetMap.Map[LoopX, LoopY].Empire > 0) then
              InterfaceList.Items[InterfaceList.Items.IndexOf('Empire_Player' + IntToStr(PlanetMap.Map[LoopX, LoopY].Empire))].Draw(DXDraw.Surface, LoopX * TILESIZE - StartX, LoopY * TILESIZE - StartY, 0);
           end;

        if (bRightMouseDown) then
           begin
           //inc(iInterface_Frame_Mouse);
           //if (iInterface_Frame_Mouse >= MAX_FRAMES_INTERFACE) then
           //   iInterface_Frame_Mouse := 0;

           //tmpInt := InterfaceList.Items.IndexOf('MouseDown');
           //if (tmpInt >= 0) then
           //   InterfaceList.Items[tmpInt].Draw(DXDraw.Surface, iMouseSX - StartX - 22, iMouseSY - StartY - 22, iInterface_Frame_Mouse);
           end;

        if (bLeftMouseDown) and (iLeftMouseX <> -1) and (iLeftMouseY <> -1) then
           begin

           end;
        end;
end;

procedure TMainform.Game_Engine_Planet_MiniMapDraw;
begin
// do we need this?
end;

procedure TMainform.Game_GetInput;
begin
DXInput.Update;

if (iViewMode = VIEW_GALAXY) then
   begin
   if isLeft in DXInput.States then
      if (iGalaxy_StartX > -SCREENSIZE - 80) then
         dec(iGalaxy_StartX, 12);
   if isRight in DXInput.States then
      if (iGalaxy_StartX < SCREENSIZE - DXDraw.SurfaceWidth + 100) then
         inc(iGalaxy_StartX, 12);
   if isUp in DXInput.States then
      if (iGalaxy_StartY > -SCREENSIZE - 80) then
         dec(iGalaxy_StartY, 12);
   if isDown in DXInput.States then
      if (iGalaxy_StartY < SCREENSIZE - DXDraw.SurfaceHeight + 100) then
         inc(iGalaxy_StartY, 12);

   if (iGalaxy_StartX < -SCREENSIZE - 80)
   and (iViewMode = VIEW_GALAXY) then
       iGalaxy_StartX := -SCREENSIZE - 80;
   if (iGalaxy_StartX > SCREENSIZE - DXDraw.SurfaceWidth + 100)
   and (iViewMode = VIEW_GALAXY) then
       iGalaxy_StartX := SCREENSIZE - DXDraw.SurfaceWidth + 100;
   if (iGalaxy_StartY < -SCREENSIZE - 80)
   and (iViewMode = VIEW_GALAXY) then
       iGalaxy_StartY := -SCREENSIZE - 80;
   if (iGalaxy_StartY > SCREENSIZE - DXDraw.SurfaceHeight + 100)
   and (iViewMode = VIEW_GALAXY) then
       iGalaxy_StartY := SCREENSIZE - DXDraw.SurfaceHeight + 100;
   end
else
if (iViewMode = VIEW_PLANET) then
   begin
   if (isLeft in DXInput.States)
   or (iMouseSX < 12) then
      if (Game.Planet[iActivePlanet].Planet_StartX >= 12) then
         dec(Game.Planet[iActivePlanet].Planet_StartX, 12);
   if (isRight in DXInput.States)
   or (iMouseSX > DXDraw.Width - 12) then
      if (Game.Planet[iActivePlanet].Planet_StartX <= PLANETMAPSIZE * TILESIZE - 12 - DXDraw.SurfaceWidth) then
         inc(Game.Planet[iActivePlanet].Planet_StartX, 12);
   if (isUp in DXInput.States)
   or (iMouseSY < 12) then
      if (Game.Planet[iActivePlanet].Planet_StartY >= 12) then
         dec(Game.Planet[iActivePlanet].Planet_StartY, 12);
   if (isDown in DXInput.States)
   or (iMouseSY > DXDraw.Height - 12) then
      if (Game.Planet[iActivePlanet].Planet_StartY <= PLANETMAPSIZE * TILESIZE - 12 - DXDraw.SurfaceHeight) then
         inc(Game.Planet[iActivePlanet].Planet_StartY, 12);
   end;
end;

procedure TMainform.Game_Init;
var i: Integer;
begin
bDrawGrid := False;
iOrbitZoom := ZOOM_NORMAL;
iViewMode := VIEW_PLANET;
iZoomMode := ZOOM_IN;

iLocalPlayer := 1;

for i := 1 to MAX_PLANETS do
    begin
    Game.Planet[i].Create;
    Game.Planet[i].POutpost.Create(i);
    end;

Game_Load;
//Galaxy_Random;
//Game_Save;

for i := 1 to MAX_PLAYERS do
    Game.Player[i].Create;

// Init start planet - Begin
if (bDebugMode) then
   begin
   Randomize;
   Game.Player[iLocalPlayer].StartPlanet := Random(MAX_PLANETS - 1) + 2;

   Game_Set_HomePlanet(Game.Player[iLocalPlayer].StartPlanet);
   end;
// Init start planet - End

//GamePanel_MenuItem3.Enabled := False;
end;

procedure TMainform.Game_Load;
begin
if (not FileExists(sPathname + FOLDER_DATA + FILE_GALAXY)) then
   exit;

AssignFile(GameFile, sPathname + FOLDER_DATA + FILE_GALAXY);
Reset(GameFile);
Read(GameFile, Game);
CloseFile(GameFile);
end;

procedure TMainform.Game_MainLoop;
var i, p: Integer;
begin
iFramesPassed := 0;

for p := 1 to MAX_Planets do
    begin
    Game.Planet[p].Planet_StartX := 0;
    Game.Planet[p].Planet_StartY := 0;
    Game.Planet[p].lBuildingList := TList.Create;
    Game.Planet[p].lShipList := TList.Create;
    Game.Planet[p].lShipSelectionList := TList.Create;
    Game.Planet[p].lShotList := TList.Create;
    end;

TechTree_Build;
TechTree_Refresh;

GamePanel_InterfaceBottomRegister_Image1Click(Self);

while (bGameRunning) do
      begin
      if (not DXDraw.CanDraw) then
         exit;

      if (AnimateNextFrame(60)) then
         begin
         inc(iFramesPassed);

         if (iFramesPassed > 1000000) then
            iFramesPassed := 0;
         
         inc(Frames);
         if (Frames >= MAX_FRAMES_PLANET) then
            Frames := 0;

         DXDraw.Surface.Fill(0);

         Game_ProcessPlanets;

         Game_Engine;

         for p := 1 to MAX_Planets do
             begin
             Game.Planet[p].ProcessShots;
             if (Game.Planet[p].lShotList <> nil) then
                for i := 0 to Game.Planet[p].lShotList.Count - 1 do
                    begin
                    WeaponList.Items[PShot(Game.Planet[p].lShotList.Items[i]).SType].Draw(DXDraw.Surface,
                                                                                          PShot(Game.Planet[p].lShotList.Items[i]).X - Game.Planet[p].Planet_StartX,
                                                                                          PShot(Game.Planet[p].lShotList.Items[i]).Y - Game.Planet[p].Planet_StartY,
                                                                                          PShot(Game.Planet[p].lShotList.Items[i]).Dir);
                    end;
             end;

         case (iViewMode) of
              VIEW_ORBIT,
              VIEW_GALAXY: begin
                           GamePanel_InterfaceTopRight_Label_Food.Caption := IntToStr(Game.Player[iLocalPlayer].ResourcesGlobal.Food);
                           GamePanel_InterfaceTopRight_Label_Hydrogen.Caption := IntToStr(Game.Player[iLocalPlayer].ResourcesGlobal.Hydrogen);
                           GamePanel_InterfaceTopRight_Label_Iron.Caption := IntToStr(Game.Player[iLocalPlayer].ResourcesGlobal.Iron);
                           end;
              VIEW_PLANET: begin
                           GamePanel_InterfaceTopRight_Label_Food.Caption := IntToStr(Game.Player[iLocalPlayer].ResourcesLocal[iActivePlanet].Food);
                           GamePanel_InterfaceTopRight_Label_Hydrogen.Caption := IntToStr(Game.Player[iLocalPlayer].ResourcesLocal[iActivePlanet].Hydrogen);
                           GamePanel_InterfaceTopRight_Label_Iron.Caption := IntToStr(Game.Player[iLocalPlayer].ResourcesLocal[iActivePlanet].Iron);
                           end;
         end;

         if (bShowMenu) then
            begin
            for i := 0 to (DXDraw.SurfaceHeight div InterfaceList.Items[INTERFACE_SHADOW].PatternHeight) do
                for p := 0 to (DXDraw.SurfaceWidth div InterfaceList.Items[INTERFACE_SHADOW].PatternWidth) do
                    InterfaceList.Items[INTERFACE_SHADOW].Draw(DXDraw.Surface, p * InterfaceList.Items[INTERFACE_SHADOW].PatternWidth, i * InterfaceList.Items[INTERFACE_SHADOW].PatternHeight, 0);
            end;

         DXDraw.Flip;

         Game_GetInput;

         Application.ProcessMessages;
         end;
      end;
end;

procedure TMainform.Game_Menu_Hide;
begin
bShowMenu := False;
GamePanel_Interface_Menu.SendToBack;
GamePanel_Interface_Menu.Visible := false;
end;

procedure TMainform.Game_Menu_Show;
begin
bShowMenu := True;
GamePanel_Interface_Menu.BringToFront;
GamePanel_Interface_Menu.Visible := True;
end;

procedure TMainform.GameMessage_Raise(ActionType, PlanetIndex: Word; AffUnit: LongInt; X, Y, tmpInt: Integer);
var p: PGameMessage;
begin
GetMem(p, SizeOf(TGameMessage));
p^.ActionType := ActionType;
p^.tmpInt := tmpInt;
p^.X := X;
p^.Y := Y;
p^.Z := PlanetIndex;

PShip(Game.Planet[PlanetIndex].lShipList[AffUnit]).Messages.Capacity := PShip(Game.Planet[PlanetIndex].lShipList[AffUnit]).Messages.Count;
PShip(Game.Planet[PlanetIndex].lShipList[AffUnit]).Messages.Add(p);
end;

procedure TMainform.Game_MovieAddToPlayList(Filename: String);
begin
Game_MoviePlayList.Add(Filename);
end;

procedure TMainform.Game_MovieNext;
begin
MovieTimer.Enabled := False;

if (Game_MoviePlayList.Count > 1) then
   begin
   Game_MoviePlayList.Delete(0);
   Game_MoviePlay;
   end
else
   Game_MovieStop;
end;

procedure TMainform.Game_MoviePlay;
begin
Screen.Cursor := crNone;
Application.ProcessMessages;
MoviePanel.BringToFront;
MediaPlayer.Display := MoviePanel;
MediaPlayer.FileName := sPathname + FOLDER_DATA + FOLDER_MOVIES + Game_MoviePlayList[0];
MediaPlayer.Open;
MediaPlayer.DisplayRect := MoviePanel.ClientRect;
MediaPlayer.EndPos := MediaPlayer.TrackLength[0];
MediaPlayer.Play;
MovieTimer.Enabled := True;
end;

procedure TMainform.Game_MovieStop;
begin
MovieTimer.Enabled := False;
MediaPlayer.Stop;
MoviePanel.SendToBack;
Screen.Cursor := crDefault;
end;

procedure TMainform.Game_Planet_Goto(Index: Integer);
begin
// save actual planetmap
Game_PlanetMap_Save('Planet' + IntToStr(iActivePlanet) + '.pm');

// load new planetmap
iActivePlanet := Index;
Game_PlanetMap_Load('Planet' + IntToStr(Index) + '.pm');

iViewMode := VIEW_PLANET;
Game_CalculateEnergie;
end;

procedure TMainform.Game_PlanetMap_Load(Filename: String);
begin
if (not FileExists(sPathname + FOLDER_DATA + FOLDER_PLANETS + Filename)) then
   begin
   PlanetMap := PlanetEmpty;
   if (Game.Planet[iActivePlanet].PType <> '') then
      TerrainList.Items.LoadFromFile(sPathname + FOLDER_DATA + 'Terrain_Planet_' + Game.Planet[iActivePlanet].PType + '.dxg')
   else
      TerrainList.Items.LoadFromFile(sPathname + FOLDER_DATA + 'Terrain_Planet_SUN.dxg');
   exit;
   end;

AssignFile(PlanetMapFile, sPathname + FOLDER_DATA + FOLDER_PLANETS + Filename);
Reset(PlanetMapFile);
Read(PlanetMapFile, PlanetMap);
CloseFile(PlanetMapFile);

if (Game.Planet[iActivePlanet].PType <> '') then
   TerrainList.Items.LoadFromFile(sPathname + FOLDER_DATA + 'Terrain_Planet_' + Game.Planet[iActivePlanet].PType + '.dxg')
else
   TerrainList.Items.LoadFromFile(sPathname + FOLDER_DATA + 'Terrain_Planet_SUN.dxg');
end;

procedure TMainform.Game_PlanetMap_Save(Filename: String);
begin
AssignFile(PlanetMapFile, sPathname + FOLDER_DATA + FOLDER_PLANETS + Filename);
ReWrite(PlanetMapFile);
Write(PlanetMapFile, PlanetMap);
CloseFile(PlanetMapFile);
end;

procedure TMainform.Game_ProcessPlanets;
var b, p{, s}: Integer;
begin
for p := 1 to MAX_PLANETS do
    begin
    Game.Player[iLocalPlayer].ResourcesLocal[p].Voltage := 0;
    
    if (Game.Planet[p].lBuildingList <> nil) then
       for b := 1 to Game.Planet[p].lBuildingList.Count - 1 do
           begin
           if (PBuilding(Game.Planet[p].lBuildingList.Items[b]).SendTransporter) then
              dec(PBuilding(Game.Planet[p].lBuildingList.Items[b]).ProductionDuration, iElapsedTime);
           if (PBuilding(Game.Planet[p].lBuildingList.Items[b]).ProductionDuration <= 0) then
               begin
               Game.Player[iLocalPlayer].ResourcesLocal[p].Food     := Game.Player[iLocalPlayer].ResourcesLocal[p].Food     - PBuilding(Game.Planet[p].lBuildingList.Items[b]).Resources_Used.Food;
               Game.Player[iLocalPlayer].ResourcesLocal[p].Hydrogen := Game.Player[iLocalPlayer].ResourcesLocal[p].Hydrogen - PBuilding(Game.Planet[p].lBuildingList.Items[b]).Resources_Used.Hydrogen;
               Game.Player[iLocalPlayer].ResourcesLocal[p].Iron     := Game.Player[iLocalPlayer].ResourcesLocal[p].Iron     - PBuilding(Game.Planet[p].lBuildingList.Items[b]).Resources_Used.Iron;
               Game.Player[iLocalPlayer].ResourcesLocal[p].Unused   := Game.Player[iLocalPlayer].ResourcesLocal[p].Unused   - PBuilding(Game.Planet[p].lBuildingList.Items[b]).Resources_Used.Unused;
               GameMessage_Raise(acGoto, p, PBuilding(Game.Planet[p].lBuildingList.Items[b]).Stage, PBuilding(Game.Planet[p].lBuildingList.Items[b]).X, PBuilding(Game.Planet[p].lBuildingList.Items[b]).Y, -1);
               GameMessage_Raise(acHarvest, p, PBuilding(Game.Planet[p].lBuildingList.Items[b]).Stage, p , -1, b);
               GameMessage_Raise(acComeBack, p, PBuilding(Game.Planet[p].lBuildingList.Items[b]).Stage, PBuilding(Game.Planet[p].lBuildingList.Items[0]).X, PBuilding(Game.Planet[p].lBuildingList.Items[0]).Y + 2, 0);
               PBuilding(Game.Planet[p].lBuildingList.Items[b]).ProductionDuration := PBuilding(Game.Planet[p].lBuildingList.Items[b]).MaxProductionDuration;
               end;
{           else
              if (PBuilding(Game.Planet[p].lBuildingList.Items[b]).ProductionDuration <= 0) then
                 PBuilding(Game.Planet[p].lBuildingList.Items[b]).ProductionDuration := PBuilding(Game.Planet[p].lBuildingList.Items[b]).MaxProductionDuration;
}
           if (PBuilding(Game.Planet[p].lBuildingList.Items[b]).Owner = iLocalPlayer) then
              Game.Player[iLocalPlayer].ResourcesLocal[p].Voltage := Game.Player[iLocalPlayer].ResourcesLocal[p].Voltage
                                                                     + PBuilding(Game.Planet[p].lBuildingList.Items[b]).Resources_Produced.Voltage
                                                                     - PBuilding(Game.Planet[p].lBuildingList.Items[b]).Resources_Used.Voltage;
           if (p = iActivePlanet) then
              Game_CalculateEnergie;
           end;

    if (Game.Planet[p].lShipList <> nil) then
       Game_Ships_Move(p);
    end;
end;

procedure TMainform.Game_ResizeInterface;
var i: Integer;
begin
Interface_StartIndex := 0;

// Game Menu Panel
GamePanel_Interface_Menu.Left := (Mainform.ClientWidth - GamePanel_Interface_Menu.Width) div 2;
GamePanel_Interface_Menu.Top := (Mainform.ClientHeight - GamePanel_Interface_Menu.Height) div 2;

// Selection Panel
GamePanel_InterfaceBottom_Selection.Width := GamePanel_InterfaceBottomRight_Image.Left - GamePanel_InterfaceBottom_Selection.Left - 6;

// Buildings Panel
GamePanel_InterfaceBottom_Buildings.Width := GamePanel_InterfaceBottom_Selection.Width;
GamePanel_InterfaceBottom_Buildings_ScrollRight.Left := GamePanel_InterfaceBottom_Buildings.Width - GamePanel_InterfaceBottom_Buildings_ScrollRight.Width;
// in "GamePanel_InterfaceBottom_Buildings.Tag" wird die Anzahl der sichtbaren Einträge gespeichert
GamePanel_InterfaceBottom_Buildings.Tag := Trunc((GamePanel_InterfaceBottom_Buildings_ScrollRight.Left - GamePanel_InterfaceBottom_Buildings_ScrollLeft.Width) / 100);

for i := 0 to MAX_INTERFACE_ITEMS do
    begin
    if (i < GamePanel_InterfaceBottom_Buildings.Tag) then
       begin
       if (InterfaceItem_Border[i] = nil) then
          begin
          InterfaceItem_Border[i] := TImage.Create(Self);
          InterfaceItem_Border[i].Parent := activeInterfaceTab;
          with (InterfaceItem_Border[i]) do
               begin
               AutoSize := True;
               Left := 46 + i * 100;
               Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'itemborder.bmp');
               Top := 4;
               Transparent := True;
               Visible := True;
               end;
          end
       else
          begin
          InterfaceItem_Border[i].Visible := True;
          if (InterfaceItem_Buildings[i] <> nil) then
             begin
             InterfaceItem_Buildings[i].Visible := True;
             InterfaceItem_Buildings[i].BringToFront;
             end;
          if (InterfaceItem_Ships[i] <> nil) then
             begin
             InterfaceItem_Ships[i].Visible := True;
             InterfaceItem_Ships[i].BringToFront;
             end;
          end;
       end
    else
       begin
       if (InterfaceItem_Border[i] <> nil) then
          begin
          InterfaceItem_Border[i].Visible := False;
          if (InterfaceItem_Buildings[i] <> nil) then
             begin
             InterfaceItem_Buildings[i].Visible := False;
             end;
          if (InterfaceItem_Ships[i] <> nil) then
             begin
             InterfaceItem_Ships[i].Visible := False;
             end;
          end;
       end;
    end;

// Ships Panel
GamePanel_InterfaceBottom_Ships.Width := GamePanel_InterfaceBottom_Selection.Width;
GamePanel_InterfaceBottom_Ships_ScrollRight.Left := GamePanel_InterfaceBottom_Buildings_ScrollRight.Left;

GamePanel_InterfaceBottom_Ships.Tag := Trunc((GamePanel_InterfaceBottom_Ships_ScrollRight.Left - GamePanel_InterfaceBottom_Ships_ScrollLeft.Width) / 100);

// Research Panel
GamePanel_InterfaceBottom_Research.Width := GamePanel_InterfaceBottom_Selection.Width;
end;

procedure TMainform.Game_Save;
begin
AssignFile(GameFile, sPathname + FOLDER_DATA + FILE_GALAXY);
ReWrite(GameFile);
Write(GameFile, Game);
CloseFile(GameFile);
end;

procedure TMainform.Game_Select(X, Y: Integer);
begin
// Prüfe ob auf ein Gebäude geklickt wurde
Game.Planet[iActivePlanet].iSelectedBuilding := Game_Building_AtPos(X, Y);
// Wenn nicht...
if (Game.Planet[iActivePlanet].iSelectedBuilding <> -1) then
   begin
   if (Game.Planet[iActivePlanet].lShipSelectionList = nil) then
      Game.Planet[iActivePlanet].lShipSelectionList := TList.Create;
   Game.Planet[iActivePlanet].lShipSelectionList.Clear;

   //Game.Planet[iActivePlanet].lBuildingList[Game.Planet[iActivePlanet].iSelectedBuilding];
   end;
end;

procedure TMainform.Game_SelectionInterfaceBuild;
var i, tmpInt: Integer;
begin
if (Game.Planet[iActivePlanet].lShipSelectionList = nil) then
   begin
   Game.Planet[iActivePlanet].lShipSelectionList := TList.Create;
   Game.Planet[iActivePlanet].lShipSelectionList.Clear;
   exit;
   end;

for i := 0 to 9 do
    begin
    if (activeSelectionShip[i] <> nil) then
       activeSelectionShip[i].Visible := False;
    if (activeSelectionHitPoints[i] <> nil) then
       activeSelectionHitPoints[i].Visible := False;
    end;

if (Game.Planet[iActivePlanet].lShipSelectionList.Count <= 0) then
   exit;

for i := 0 to Game.Planet[iActivePlanet].lShipSelectionList.Count - 1 do
      begin
      if (activeSelectionShip[i] = nil) then
         begin
         activeSelectionShip[i] := TImage.Create(Self);
         activeSelectionShip[i].Parent := GamePanel_InterfaceBottom_Selection;
         end;
      with (activeSelectionShip[i]) do
           begin
           Left := i * 48 + 12;
           Top := 12;
           tmpInt := ShipList.Items.IndexOf(PShip(Game.Planet[iActivePlanet].lShipList[Integer(Game.Planet[iActivePlanet].lShipSelectionList[i])]).Image);
           Picture := ShipList.Items[tmpInt].Picture;
           Width := ShipList.Items[tmpInt].PatternWidth;
           Height := ShipList.Items[tmpInt].PatternHeight;
           Transparent := True;
           Visible := True;
           end;

      if (activeSelectionHitPoints[i] = nil) then
         begin
         activeSelectionHitPoints[i] := TImage.Create(Self);
         activeSelectionHitPoints[i].Parent := GamePanel_InterfaceBottom_Selection;
         end;
      with (activeSelectionHitPoints[i]) do
           begin
           Left := i * 48 + 16;
           Top := 12;
           Picture := InterfaceList.Items[INTERFACELIST_HITPOINTS].Picture;
           Width := Round(InterfaceList.Items[INTERFACELIST_HITPOINTS].PatternWidth * (PShip(Game.Planet[iActivePlanet].lShipList[Integer(Game.Planet[iActivePlanet].lShipSelectionList[i])]).HitPoints / PShip(Game.Planet[iActivePlanet].lShipList[Integer(Game.Planet[iActivePlanet].lShipSelectionList[i])]).MaxHitPoints));
           Height := InterfaceList.Items[INTERFACELIST_HITPOINTS].PatternHeight;
           Transparent := True;
           Visible := True;
           end;
      end;
end;

procedure TMainform.Game_Set_HomePlanet(Index: Integer);
begin
iActivePlanet := Index;

Game_PlanetMap_Load('Planet' + IntToStr(iActivePlanet) + '.pm');

Game.Planet[iActivePlanet].PDiscovered := True;
Game.Planet[iActivePlanet].ShipMenuIndex := -1;
Game.Planet[iActivePlanet].Visited := True;
Game.Player[iLocalPlayer].ResourcesLocal[iActivePlanet] := Game.Player[iLocalPlayer].ResourcesGlobal;
end;

function TMainform.Game_Ship_AtPos(X, Y: Integer; UserSelect: Boolean): Integer;
var i: Integer;
begin
Result := -1;
if (Game.Planet[iActivePlanet].lShipList.Count <= -1) then
   exit;
for i := 0 to Game.Planet[iActivePlanet].lShipList.Count - 1 do
    if (PShip(Game.Planet[iActivePlanet].lShipList.Items[i]).X = X)
    and (PShip(Game.Planet[iActivePlanet].lShipList.Items[i]).Y = Y)
    and (PShip(Game.Planet[iActivePlanet].lShipList.Items[i]).Visible) then
        begin
        if (LowerCase(PShip(Game.Planet[iActivePlanet].lShipList.Items[i]).Name) = 'transporter')
        and (UserSelect) then
            exit;
        Result := i;
        exit;
        end;
end;

procedure TMainform.Game_Ship_Create(iPlanet, iPlayer, X, Y: Integer; Ship: String);
var p : PShip;
    u, v: Integer;
begin
if (Game.Planet[iPlanet].lShipList = nil) then
   Game.Planet[iPlanet].lShipList := TList.Create;

if (Ship = '') then
   exit;

tmpShip := Game_Ship_Load(Ship);


if (LowerCase(Ship) <> 'transporter') then
   begin
   if (not bDebugMode) then
      begin
      if (iPlayer = iLocalPlayer) then
         begin
         if (not Game.Player[iPlayer].EnougthResources(iPlanet, tmpShip.Resources_Needed))
         or (not MeetRequirements(tmpShip.Research_Needed)) then
            exit;
         end;
      end;
   end;


GetMem(p, SizeOf(TShip));
p^ := tmpShip;
p^.Dir := Random(8);
p^.Frame := 0;
p^.GameState := gsIdle;
p^.MaxFrames[gsIdle] := 1;
p^.MaxFrames[gsAttack] := 2;
p^.Messages := TList.Create;
p^.HitPoints := p^.MaxHitPoints;
p^.Image := Ship;
p^.Owner := iPlayer;
p^.Position.Z := iPlanet;
p^.SmoothX := X * TILESIZE;
p^.SmoothY := Y * TILESIZE;
p^.Stage := Game.Planet[iPlanet].lShipList.Count;
p^.Target := -1;
p^.Visible := True;
p^.X := X;
p^.Y := Y;
p^.NewX := p^.X;
p^.NewY := p^.Y;

if (LowerCase(Ship) = 'transporter') then
   p^.Visible := False;

//PlanetMap.Map[X, Y].Passable := False;
for u := 0 to 2 do
    for v := 0 to 2 do
        if p^.Size[u, v] then
           begin
           PlanetMap.Map[X + u, Y + v].Passable := False;
           end;

Game.Planet[iPlanet].lShipList.Capacity := Game.Planet[iPlanet].lShipList.Count;
Game.Planet[iPlanet].lShipList.Add(p);

if (iPlayer = iLocalPlayer) then
   begin
   Game.Player[iPlayer].SubtractResources(iPlanet, tmpShip.Resources_Needed);
   Net_SendMessage(DX_SHIP_NEW, DPID_ALLPLAYERS, IntToStr(iPlanet) + '|' + IntToStr(iPlayer) + '|' + IntToStr(X) + '|' + IntToStr(Y) + '|' + Ship);
   end;
end;

function TMainform.Game_Ship_Load(Filename: String): TShip;
var FName: String;
begin
FName := ChangeFileExt(sPathname + FOLDER_DATA + FOLDER_SHIPS + Filename, '.shp');

if not Fileexists(FName) then
   exit;

AssignFile(tmpShipFile, FName);
Reset(tmpShipFile);
Read(tmpShipFile, Result);
CloseFile(tmpShipFile);
//Result := tmpShip;
end;

procedure TMainform.Game_Ship_MultiSelect(X1, Y1, X2, Y2: Integer);
var tmpInt: Integer;
begin
if (Game.Planet[iActivePlanet].lShipList = nil) then
   Game.Planet[iActivePlanet].lShipList := TList.Create;

GamePanel_InterfaceBottom_Selection.BringToFront;
GamePanel_InterfaceBottomRegister_Image1.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottomRegister_Image2.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottomRegister_Image3.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');

if (Game.Planet[iActivePlanet].lShipList.Count < 0) then
   exit;

if (Game.Planet[iActivePlanet].lShipSelectionList = nil) then
   Game.Planet[iActivePlanet].lShipSelectionList := TList.Create;

Game.Planet[iActivePlanet].lShipSelectionList.Clear;

if X2 < X1 then
   begin
   tmpInt := X2;
   X2 := X1;
   X1 := tmpInt;
   end;
if Y2 < Y1 then
   begin
   tmpInt := Y2;
   Y2 := Y1;
   Y1 := tmpInt;
   end;

for tmpInt := 0 to Game.Planet[iActivePlanet].lShipList.Count - 1 do
    if (PShip(Game.Planet[iActivePlanet].lShipList.Items[tmpInt]).X >= X1) and (PShip(Game.Planet[iActivePlanet].lShipList.Items[tmpInt]).X <= X2)
    and (PShip(Game.Planet[iActivePlanet].lShipList.Items[tmpInt]).Y >= Y1) and (PShip(Game.Planet[iActivePlanet].lShipList.Items[tmpInt]).Y <= Y2)
    and (PShip(Game.Planet[iActivePlanet].lShipList.Items[tmpInt]).Owner = iLocalPlayer)
    and (PShip(Game.Planet[iActivePlanet].lShipList.Items[tmpInt]).Visible)
    and not (LowerCase(PShip(Game.Planet[iActivePlanet].lShipList.Items[tmpInt]).Name) = 'transporter') then
        begin
        Game.Planet[iActivePlanet].lShipSelectionList.Add(Pointer(tmpInt));
        end;

Game_SelectionInterfaceBuild;

Game.Planet[iActivePlanet].iSelectedBuilding := -1;
iLeftMouseX := -1;
iLeftMouseY := -1;
end;

procedure TMainform.Game_Ships_Move(PlanetIndex: Integer);
var i: Integer;
begin
if (Game.Planet[PlanetIndex].lShipList <> nil)
and (Game.Planet[PlanetIndex].lShipList.Count > 0) then
    begin
    for i := 0 to Game.Planet[PlanetIndex].lShipList.Count - 1 do
        begin
        PShip(Game.Planet[PlanetIndex].lShipList[i]).AutoAttack;
        if (PShip(Game.Planet[PlanetIndex].lShipList[i]).Target <> -1) then
           PShip(Game.Planet[PlanetIndex].lShipList[i]).Attack(PShip(Game.Planet[PlanetIndex].lShipList[i]).Target);
        PShip(Game.Planet[PlanetIndex].lShipList[i])^.ProcessMessages;
        PShip(Game.Planet[PlanetIndex].lShipList[i])^.Move2;
        end;
    end;
end;

procedure TMainform.Game_Start;
begin
GamePanel.BringToFront;
bGameRunning := True;
Game_MainLoop;
end;

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////// Game - End /////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////



////////////////////////////////////////////////////////////////////////////////
/////////////////////////////// Ship - Begin ///////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

procedure TShip.Animate;
begin
inc(Frame);
if (GameState = gsDying)
and (Frame >= MaxFrames[GameState]) then
   begin
   exit;
   end;
if (Frame >= MaxFrames[GameState]) then
   begin
   Frame := 0;
   end;
end;

procedure TShip.AutoAttack;
var i: Integer;
begin
if (GameState = gsAttack)
and (Target <> -1) then
    exit;
for i := 0 to Mainform.Game.Planet[Position.Z].lShipList.Count - 1 do
    if (PShip(Mainform.Game.Planet[Position.Z].lShipList[i]).Owner <> Owner) then
       if InRange(PShip(Mainform.Game.Planet[Position.Z].lShipList[i]).X, PShip(Mainform.Game.Planet[Position.Z].lShipList[i]).Y, AttackRange) then
          begin
          GameState := gsAttack;
          Target := i;
          Attack(Target);
          end;
end;

procedure TShip.Attack(TargetShip: Integer);
var p: PShot;
begin
if Mainform.Game.Planet[Position.Z].lShotList = nil then
   Mainform.Game.Planet[Position.Z].lShotList := TList.Create;
GameState := gsAttack;
Target := TargetShip;
//if Mainform.Game.Planet[Position.Z].lShotList.Count <= 0 then
//   exit;
if InRange(PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).X, PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).Y, AttackRange) then
   begin
   ChangeDir(PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).X, PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).Y);
   if (Round(Mainform.iFramesPassed) mod TIMETO_ATTACK = 0) then
      begin
      if (PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).HitPoints <= 0) then
         begin
//         Mainform.Ship_Destroy(Target);
         Target := -1;
         GameState := gsIdle;
         end
      else
         begin
         GetMem(p, SizeOf(TShot));
         p^.Dir := Dir;
         p^.DX := PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).X - X;
         p^.DY := PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).Y - Y;
         p^.Range := Round(sqrt(sqr(PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).X - X) + sqr(PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).Y - Y)) * TILESIZE) - 12;
// Stage enthält im Moment den Index(Tag) des angreifenden Schiffs; muss noch geändert werden
         p^.Source := Stage;
         p^.Speed := 6.0;
         p^.SType := 0;
         p^.X := (X * TILESIZE) + 16;
         p^.Y := (Y * TILESIZE) + 24;
         Mainform.Game.Planet[Position.Z].lShotList.Add(p);
         end;
      end;
   end
else
   MoveTo(PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).X, PShip(Mainform.Game.Planet[Position.Z].lShipList[TargetShip]).Y);
end;

procedure TShip.ChangeDir(DX, DY: Integer);
begin
if (DX < X) then
   begin
   if (DY < Y) then
      Dir := 7
   else
      if (DY = Y) then
         Dir := 6
   else
      if (DY > Y) then
         Dir := 5
   end
else
   if (DX = X) then
      begin
      if (DY < Y) then
         Dir := 0
      else
         if (DY > Y) then
            Dir := 4
      end
else
   if (DX > X) then
      begin
      if (DY < Y) then
         Dir := 1
      else
         if (DY = Y) then
            Dir := 2
      else
         if (DY > Y) then
            Dir := 3
      end;
end;

function TShip.FindNearest(DX, DY: Integer): TPoint;
var u, v: Integer;
//    count, i: Integer;
begin
Result.X := DX;
Result.Y := DY;

u := 0;
v := 0;

if (Mainform.PlanetMap.Map[DX + u, DY + v].Passable) then
   begin
   Result.X := DX + u;
   Result.Y := DY + v;
   exit;
   end;

v := 0;
repeat
u := 0;
repeat
if (Mainform.PlanetMap.Map[X + u, Y + v].ShipIndex = -1)
or (Mainform.PlanetMap.Map[X + u, Y + v].ShipIndex = Stage) then
   begin
   Result.X := X + u;
   Result.Y := Y + v;
   exit;
   end;
inc(u);
until u >= 4;
inc(v);
until v >= 4;
end;

function TShip.InRange(TargetX, TargetY, Range: Integer): Boolean;
begin
Result := False;
if (TargetX >= X - Range) and (TargetX <= X + Range)
and (TargetY >= Y - Range) and (TargetY <= Y + Range) then
    Result := True;
end;

procedure TShip.Harvest;
var tmpInt: Integer;
    ErrorCount : Integer;
begin
GameState := gsHarvest;
tmpInt := Mainform.Game_Building_AtPos(X, Y);
if tmpInt <= -1 then
   begin
   GameState := gsIdle;
   exit;
   end;
ErrorCount := 0;
if (PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Food > 0) then
   begin
   PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Food := PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Food - 100;
   Resources_Carried.Food := Resources_Carried.Food + 100;
   end
else
   inc(ErrorCount);
if (PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Hydrogen > 0) then
   begin
   PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Hydrogen := PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Hydrogen - 100;
   Resources_Carried.Hydrogen := Resources_Carried.Hydrogen + 100;
   end
else
   inc(ErrorCount);
if (PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Iron > 0) then
   begin
   PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Iron := PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Iron - 100;
   Resources_Carried.Iron := Resources_Carried.Iron + 100;
   end
else
   inc(ErrorCount);
if (PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Unused > 0) then
   begin
   PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Unused := PBuilding(Mainform.Game.Planet[Position.Z].lBuildingList.Items[tmpInt]).Resources_Produced.Unused - 100;
   Resources_Carried.Unused := Resources_Carried.Unused + 100;
   end
else
   inc(ErrorCount);
if ErrorCount >= 4 then
   GameState := gsIdle;
end;

procedure TShip.Move;
var ax, ay: Integer;
    au, av: Integer;
    tmpPoint : TPoint;
begin
if ((X = NewX)
and (Y = NewY))
and ((SmoothX = 0)
and (SmoothY = 0)) then
    exit;

if (NewX > X) then
   ax := 1
else
   if (NewX < X) then
      ax := -1
else
   ax := 0;
if (NewY > Y) then
   ay := 1
else
   if (NewY < Y) then
      ay := -1
else
   ay := 0;

if (ax <> 0)
or (ay <> 0) then
   begin
   tmpPoint := FindNearest(NewX, NewY);

   if (tmpPoint.X <> NewX)
   or (tmpPoint.Y <> NewY) then
      begin
      NewX := tmpPoint.X;
      NewY := tmpPoint.Y;
      end;
   end;

ChangeDir(NewX, NewY);

for av := 0 to 2 do
    for au := 0 to 2 do
        if Size[au, av] then
           Mainform.PlanetMap.Map[X + au, Y + av].Passable := True;

Smooth(ax, ay);

for av := 0 to 2 do
    for au := 0 to 2 do
        if Size[au, av] then
           Mainform.PlanetMap.Map[X + au, Y + av].Passable := False;
end;

procedure TShip.Move2;
var ax, ay: Integer;
    au, av: Integer;
    tmpPoint : TPoint;
begin
if (SmoothX = NewX * TILESIZE)
and (SmoothY = NewY * TILESIZE) then
    exit;

ax := 1;
ay := 1;

Speed := MaxSpeed;
if (Speed = 0) then
   Speed := 1;
   
if NewX * TILESIZE < SmoothX then
   ax := -1;
if (NewX * TILESIZE > SmoothX)
or (NewX * TILESIZE = SmoothX) then
   ax := 1;
if not(SmoothX = NewX * TILESIZE) then
   SmoothX := SmoothX + Speed * ax;
if NewY * TILESIZE < SmoothY then
   ay:=-1;
if (NewY * TILESIZE > SmoothY)
or (NewY = SmoothY) then
   ay:=1;
if not(SmoothY = NewY * TILESIZE) then
   SmoothY := SmoothY + Speed * ay;

if (ax <> 0)
or (ay <> 0) then
   begin
   tmpPoint := FindNearest(NewX, NewY);

   if (tmpPoint.X <> NewX)
   or (tmpPoint.Y <> NewY) then
      begin
      NewX := tmpPoint.X;
      NewY := tmpPoint.Y;
      end;
   end;

for av := 0 to 2 do
    for au := 0 to 2 do
        if Size[au, av] then
           begin
           Mainform.PlanetMap.Map[X + au, Y + av].Passable := True;
           Mainform.PlanetMap.Map[X + au, Y + av].ShipIndex := -1;
           end;

X := Round(SmoothX / TILESIZE);
Y := Round(SmoothY / TILESIZE);

for av := 0 to 2 do
    for au := 0 to 2 do
        if Size[au, av] then
           begin
           Mainform.PlanetMap.Map[X + au, Y + av].Passable := False;
           Mainform.PlanetMap.Map[X + au, Y + av].ShipIndex := Stage;
           end;

if (NewX * TILESIZE < SmoothX) then
   begin
   if (NewY * TILESIZE < SmoothY) then
      Dir := 7
   else
      if (NewY * TILESIZE = SmoothY) then
         Dir := 6
   else
      Dir := 5;
   end
else
   if (NewX * TILESIZE = SmoothX) then
      begin
      if (NewY * TILESIZE < SmoothY) then
         Dir := 0
   else
      if (NewY * TILESIZE > SmoothY) then
         Dir := 4;
      end
else
   begin
   if (NewX * TILESIZE > SmoothX) then
      begin
      if (NewY * TILESIZE < SmoothY) then
         Dir := 1
      else
         if (NewY * TILESIZE = SmoothY) then
            Dir := 2
      else
         Dir := 3;
      end
   end;
end;

procedure TShip.MoveTo(NX, NY: Integer);
begin
if (not MoveAllowed) then
   exit;

GameState := gsMove;
Target := -1;
NewX := NX;
NewY := NY;
end;

procedure TShip.ProcessMessages;
var i: Integer;
begin
if Messages.Count <= 0 then
   exit;
case PGameMessage(Messages.Items[0]).ActionType of
     acGoTo     : begin
                  Visible := True;
                  MoveTo(PGameMessage(Messages.Items[0]).X, PGameMessage(Messages.Items[0]).Y);
                  if (X = PGameMessage(Messages.Items[0]).X)
                  and (Y = PGameMessage(Messages.Items[0]).Y) then
                      Messages.Delete(0);
                  end;
     acHarvest  : begin
                  i := PGameMessage(Messages.Items[0]).tmpInt;
                  Resources_Carried := PBuilding(Mainform.Game.Planet[PGameMessage(Messages.Items[0]).Z].lBuildingList.Items[i]).Resources_Produced;
                  //Harvest;
                  //if (GameState = gsIdle) then
                     Messages.Delete(0);
                  end;
     acComeBack : begin
                  MoveTo(PGameMessage(Messages.Items[0]).X, PGameMessage(Messages.Items[0]).Y);
                  if (X = PGameMessage(Messages.Items[0]).X)
                  and (Y = PGameMessage(Messages.Items[0]).Y) then
                      begin
                      // global Resources
                      Mainform.Game.Player[Owner].ResourcesGlobal.Food     := Mainform.Game.Player[Owner].ResourcesGlobal.Food + Resources_Carried.Food;
                      Mainform.Game.Player[Owner].ResourcesGlobal.Hydrogen := Mainform.Game.Player[Owner].ResourcesGlobal.Hydrogen + Resources_Carried.Hydrogen;
                      Mainform.Game.Player[Owner].ResourcesGlobal.Iron     := Mainform.Game.Player[Owner].ResourcesGlobal.Iron + Resources_Carried.Iron;
                      Mainform.Game.Player[Owner].ResourcesGlobal.Unused   := Mainform.Game.Player[Owner].ResourcesGlobal.Unused + Resources_Carried.Unused;
                      // actual Planet
                      Mainform.Game.Player[Owner].ResourcesLocal[Position.Z].Food     := Mainform.Game.Player[Owner].ResourcesLocal[Position.Z].Food + Resources_Carried.Food;
                      Mainform.Game.Player[Owner].ResourcesLocal[Position.Z].Hydrogen := Mainform.Game.Player[Owner].ResourcesLocal[Position.Z].Hydrogen + Resources_Carried.Hydrogen;
                      Mainform.Game.Player[Owner].ResourcesLocal[Position.Z].Iron     := Mainform.Game.Player[Owner].ResourcesLocal[Position.Z].Iron + Resources_Carried.Iron;
                      Mainform.Game.Player[Owner].ResourcesLocal[Position.Z].Unused   := Mainform.Game.Player[Owner].ResourcesLocal[Position.Z].Unused + Resources_Carried.Unused;
                      Visible := False;
                      Messages.Delete(0);
                      end;
                  end;
end;
end;

procedure TShip.Smooth(ax, ay: Integer);
begin
case Dir of
     North:     begin
                SmoothY := SmoothY - Speed;
                if (SmoothY <= -TILESIZE div 2) then
                   begin
                   SmoothX := 0;
                   SmoothY := TILESIZE div 2;
                   x := x + ax;
                   y := y + ay;
                   end;
                end;
     NorthEast: begin
                SmoothX := SmoothX + Speed;
                SmoothY := SmoothY - Speed;
                if (SmoothX >= TILESIZE div 2) and (SmoothY <= -TILESIZE div 2) then
                   begin
                   SmoothX := -TILESIZE div 2;
                   SmoothY := TILESIZE div 2;
                   x := x + ax;
                   y := y + ay;
                   end;
                end;
     East:      begin
                SmoothX := SmoothX + Speed;
                if (SmoothX >= TILESIZE div 2) then
                   begin
                   SmoothX := -TILESIZE div 2;
                   SmoothY := 0;
                   x := x + ax;
                   y := y + ay;
                   end;
                end;
     SouthEast: begin
                SmoothX := SmoothX + Speed;
                SmoothY := SmoothY + Speed;
                if (SmoothX >= TILESIZE div 2) and (SmoothY >= TILESIZE div 2) then
                   begin
                   SmoothX := -TILESIZE div 2;
                   SmoothY := -TILESIZE div 2;
                   x := x + ax;
                   y := y + ay;
                   end;
                end;
     South:     begin
                SmoothY := SmoothY + Speed;
                if (SmoothY >= TILESIZE div 2) then
                   begin
                   SmoothX := 0;
                   SmoothY := -TILESIZE div 2;
                   x := x + ax;
                   y := y + ay;
                   end;
                end;
     SouthWest: begin
                SmoothX := SmoothX - Speed;
                SmoothY := SmoothY + Speed;
                if (SmoothX <= -TILESIZE div 2) and (SmoothY >= TILESIZE div 2) then
                   begin
                   SmoothX := TILESIZE div 2;
                   SmoothY := -TILESIZE div 2;
                   x := x + ax;
                   y := y + ay;
                   end;
                end;
     West:      begin
                SmoothX := SmoothX - Speed;
                if (SmoothX <= -TILESIZE div 2) then
                   begin
                   SmoothX := TILESIZE div 2;
                   SmoothY := 0;
                   x := x + ax;
                   y := y + ay;
                   end;
                end;
     NorthWest: begin
                SmoothX := SmoothX - Speed;
                SmoothY := SmoothY - Speed;
                if (SmoothX <= -TILESIZE div 2) and (SmoothY <= -TILESIZE div 2) then
                   begin
                   SmoothX := TILESIZE div 2;
                   SmoothY := TILESIZE div 2;
                   x := x + ax;
                   y := y + ay;
                   end;
                end;
   end;
end;

////////////////////////////////////////////////////////////////////////////////
/////////////////////////////// Ship - End /////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////



function TMainform.AnimateNextFrame(desiredFrameRate: Integer): Boolean;
var elapsedTime: Double;
begin
Result := False;

iGameTime := GetTickCount * 0.001;
elapsedTime := iGameTime - iOldTime;
iElapsedTime := Trunc(elapsedTime / 0.001);

if (elapsedTime > (1.0 / desiredFrameRate)) then
   begin
   iOldTime := iGameTime;
   Result := True;
   end;
end;

procedure TPlayer.Create;
begin
ActualBuild := TList.Create;
Color := 0;
Money := 0;
ResearchList := TStringList.Create;
ResourcesGlobal.Food := 400;
ResourcesGlobal.Hydrogen := 2000;
ResourcesGlobal.Iron := 3000;
ResourcesGlobal.Voltage := 0;
ResourcesGlobal.Unused := 1000;
Name := 'Player';
TechLevel := TECHLEVEL_INITIAL;
end;

function TPlayer.EnougthResources(Planet: Word; Subtract: TResourcePackage): Boolean;
begin
Result := False;

if (ResourcesGlobal.Food < Subtract.Food) then
   exit;
if (ResourcesGlobal.Hydrogen < Subtract.Hydrogen) then
   exit;
if (ResourcesGlobal.Iron < Subtract.Iron) then
   exit;
//if (ResourcesGlobal.Voltage < Subtract.Voltage) then
//   exit;
if (ResourcesGlobal.Unused < Subtract.Unused) then
   exit;

Result := True;
end;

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

procedure TMainform.DXDrawMouseDown(Sender: TObject; Button: TMouseButton;
  Shift: TShiftState; X, Y: Integer);
var i: Integer;
begin
if (bShowMenu) then
   begin
   Game_Menu_Hide;
   exit;
   end;

if (Button = mbRight) then
   begin
   bRightMouseDown := True;
   end;

if (iViewMode = VIEW_PLANET) then
   begin
   PlanetMouseDown(Sender, Button, Shift, X, Y);
   exit;
   end;

if (Button = mbLeft) then
   begin
   bLeftMouseDown := True;
   if (iViewMode = VIEW_GALAXY) then
      begin
      if (X > 1) and (X < 180)
      and (Y > 1) and (Y < 180) then
          begin
          // Mouseclick auf Minimap
          bMiniMapMouseDown := True;

          i := Round((SCREENSIZE * 2) / 180);
          iGalaxy_StartX := X * i - SCREENSIZE - DXDraw.SurfaceWidth div 2;
          iGalaxy_StartY := Y * i - SCREENSIZE - DXDraw.SurfaceHeight div 2;
          if (iGalaxy_StartX < -SCREENSIZE - 80) then
             iGalaxy_StartX := -SCREENSIZE - 80;
          if (iGalaxy_StartX > SCREENSIZE - DXDraw.SurfaceWidth + 100) then
             iGalaxy_StartX := SCREENSIZE - DXDraw.SurfaceWidth + 100;
          if (iGalaxy_StartY < -SCREENSIZE - 80) then
             iGalaxy_StartY := -SCREENSIZE - 80;
          if (iGalaxy_StartY > SCREENSIZE - DXDraw.SurfaceHeight + 100) then
             iGalaxy_StartY := SCREENSIZE - DXDraw.SurfaceHeight + 100;
          exit;
          end
      else
         begin
         // Mouseclick auf GameScreen
         for i := 1 to MAX_PLANETS do
             if (Game.Planet[i].PX - PlanetList.Items[Game.Planet[i].PSize].PatternWidth div 2 < X + iGalaxy_StartX)
             and (Game.Planet[i].PX + PlanetList.Items[Game.Planet[i].PSize].PatternWidth div 2 > X + iGalaxy_StartX)
             and (Game.Planet[i].PY - PlanetList.Items[Game.Planet[i].PSize].PatternHeight div 2 < Y + iGalaxy_StartY)
             and (Game.Planet[i].PY + PlanetList.Items[Game.Planet[i].PSize].PatternHeight div 2 > Y + iGalaxy_StartY) then
                 begin
                 Game_Planet_Goto(i);
                 break;
                 end;

         end;
      end;
   end;
end;

procedure TMainform.DXDrawMouseMove(Sender: TObject; Shift: TShiftState; X,
  Y: Integer);
var tmpInt: Integer;
begin
if (bShowMenu) then
   begin
   exit;
   end;

if (iViewMode = VIEW_GALAXY) then
   begin
   if (bMiniMapMouseDown) then
      begin
      if (X > 1) and (X < 180)
      and (Y > 1) and (Y < 180) then
          begin
          tmpInt := Round((SCREENSIZE * 2) / 180);
          iGalaxy_StartX := X * tmpInt - SCREENSIZE - DXDraw.SurfaceWidth div 2;
          iGalaxy_StartY := Y * tmpInt - SCREENSIZE - DXDraw.SurfaceHeight div 2;
          if (iGalaxy_StartX < -SCREENSIZE - 80) then
             iGalaxy_StartX := -SCREENSIZE - 80;
          if (iGalaxy_StartX > SCREENSIZE - DXDraw.SurfaceWidth + 100) then
             iGalaxy_StartX := SCREENSIZE - DXDraw.SurfaceWidth + 100;
          if (iGalaxy_StartY < -SCREENSIZE - 80) then
             iGalaxy_StartY := -SCREENSIZE - 80;
          if (iGalaxy_StartY > SCREENSIZE - DXDraw.SurfaceHeight + 100) then
             iGalaxy_StartY := SCREENSIZE - DXDraw.SurfaceHeight + 100;
          exit;
          end;
      end;
   end
else
if (iViewMode = VIEW_PLANET) then
   begin
   PlanetMouseMove(Sender, Shift, X, Y);
   end;
end;

procedure TMainform.DXDrawMouseUp(Sender: TObject; Button: TMouseButton;
  Shift: TShiftState; X, Y: Integer);
begin
if (bShowMenu) then
   begin
   exit;
   end;

if (Button = mbLeft) then
   begin
   bLeftMouseDown := False;
   bMiniMapMouseDown := False;
   case iViewMode of
        VIEW_GALAXY : begin
                      end;
        VIEW_PLANET : begin
                      PlanetMouseUp(Sender, Button, Shift, X, Y);
                      end;
   end;
   end;
if (Button = mbRight) then
   begin
   bRightMouseDown := False;
   end;
end;

procedure TMainform.MainMenu_StartLabelClick(Sender: TObject);
begin
MainMenu_Connection_Server_MaxPlayer.ItemIndex := 0;
MainMenu_Connection.BringToFront;
end;

procedure TMainform.MainMenu_Connection_ServerButtonClick(Sender: TObject);
begin
bIsServer := True;
MainMenu_Connection_Server.BringToFront;
end;

procedure TMainform.MainMenu_Connection_ClientButtonClick(Sender: TObject);
begin
bIsServer := False;
MainMenu_Connection_Client.BringToFront;
end;

procedure TMainform.MainMenu_Connection_BackClick(Sender: TObject);
begin
if (DXPlay.Opened) then
   DXPlay.Close;
MainMenu.BringToFront;
MainMenu_Connection_Connect.Enabled := True;
end;

function TMainform.LocalIP: string;
type
   TaPInAddr = array [0..10] of PInAddr;
   PaPInAddr = ^TaPInAddr;
var
    phe: PHostEnt;
    pptr: PaPInAddr;
    Buffer: array [0..63] of char;
    i: Integer;
    GInitData: TWSADATA;
begin
    WSAStartup($101, GInitData);
    Result := '';
    GetHostName(Buffer, SizeOf(Buffer));
    phe :=GetHostByName(buffer);
    if phe = nil then Exit;
    pptr := PaPInAddr(Phe^.h_addr_list);
    i := 0;
    while pptr^[i] <> nil do
    begin
      result:=StrPas(inet_ntoa(pptr^[i]^));
      Inc(i);
    end;
    WSACleanup;
end;

procedure TMainform.MainMenu_Connection_Client_SessionRefreshClick(
  Sender: TObject);
begin
Session_Refresh;
end;

procedure TMainform.Session_Refresh;
begin
if (not MainMenu_Connection_ClientButton.Down) then
   exit;

DXPlay.ProviderName := MainMenu_Connection_ProviderComboBox.Text;
DXPlay.TCPIPSetting.HostName := MainMenu_Connection_Client_ServerIP.Text;
DXPlay.TCPIPSetting.Port := 1984;
DXPlay.TCPIPSetting.Enabled := True;

//if (MainMenu_Connection_ProviderComboBox.Items.IndexOf('Internet TCP/IP Connection For DirectPlay') = MainMenu_Connection_ProviderComboBox.ItemIndex)
//or (MainMenu_Connection_ProviderComboBox.Items.IndexOf('TCP/IP-Internetverbindung für DirectPlay') = MainMenu_Connection_ProviderComboBox.ItemIndex) then
//   DXPlay.TCPIPSetting.HostName := MainMenu_Connection_Client_ServerIP.Text;

DXPlay.GetSessions;
MainMenu_Connection_Client_SessionListBox.Items := DXPlay.Sessions;
end;

procedure TMainform.TechTree_Build;
var i: Integer;
begin
for i := 0 to BuildingList.Items.Count - 1 do
    begin
    InterfaceItem_Buildings[i] := TImage.Create(Self);
    InterfaceItem_Buildings[i].Parent := GamePanel_InterfaceBottom_Buildings;
    with (InterfaceItem_Buildings[i]) do
         begin
         Height := 80;
         Hint := BuildingList.Items[i].DisplayName;
         Left := 51 + i * 100;
         //Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'Unknown.bmp');
         InterfaceItem_Buildings[i].Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + BuildingList.Items[i].DisplayName + '.bmp');
         ShowHint := True;
         Stretch := True;
         Tag := i;
         Top := 8;
         Visible := False;
         Width := 80;
         OnClick := PlanetInterfaceItem_BuildingsClick;
         end;
    end;

for i := 0 to ShipList.Items.Count - 1 do
    begin
    InterfaceItem_Ships[i] := TImage.Create(Self);
    InterfaceItem_Ships[i].Parent := GamePanel_InterfaceBottom_Ships;
    with (InterfaceItem_Ships[i]) do
         begin
         Height := 80;
         Hint := ShipList.Items[i].DisplayName;
         Left := 51 + i * 100;
         //Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'Unknown.bmp');
         InterfaceItem_Ships[i].Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + ShipList.Items[i].DisplayName + '.bmp');
         ShowHint := True;
         Stretch := True;
         Tag := i;
         Top := 8;
         Visible := False;
         Width := 80;
         OnClick := PlanetInterfaceItem_ShipsClick;
         end;
    end;
end;

procedure TMainform.TechTree_Refresh;
var i: Integer;
begin
for i := 0 to BuildingList.Items.Count - 1 do
    begin
    tmpBuilding := Game_Building_Load(BuildingList.Items[i].DisplayName);

    if (MeetRequirements(tmpBuilding.Construction_Needed)) then
       InterfaceItem_Buildings[i].Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + BuildingList.Items[i].DisplayName + '.bmp')
    else
       InterfaceItem_Buildings[i].Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'Unknown.bmp');
    end;

for i := 0 to ShipList.Items.Count - 1 do
    begin
    tmpShip := Game_Ship_Load(ShipList.Items[i].DisplayName);

    if (MeetRequirements(tmpShip.Research_Needed)) then
       InterfaceItem_Ships[i].Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + ShipList.Items[i].DisplayName + '.bmp')
    else
       InterfaceItem_Ships[i].Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'Unknown.bmp');
    end;
end;

procedure TMainform.MainMenu_Connection_ProviderComboBoxChange(
  Sender: TObject);
begin
{
if (MainMenu_Connection_ProviderComboBox.Items.IndexOf('Internet TCP/IP Connection For DirectPlay') = MainMenu_Connection_ProviderComboBox.ItemIndex) then
   begin
   MainMenu_Connection_Client_ServerIPLabel.Visible := True;
   MainMenu_Connection_Client_ServerIP.Visible := True;
   end
else
   begin
   MainMenu_Connection_Client_ServerIPLabel.Visible := False;
   MainMenu_Connection_Client_ServerIP.Visible := False;
   end;
}
end;

procedure TMainform.DXPlayAddPlayer(Sender: TObject;
  Player: TDXPlayPlayer);
begin
if (DXPlay.IsHost) then
   Net_SendMessage(DX_MAXPLAYERS, Player.ID, IntToStr(DXPlay.MaxPlayers));
if (DXPlay.MaxPlayers > 0) then
   begin
   if (DXPlay.Players.Count >= DXPlay.MaxPlayers) then
      begin
      MainMenu_Connection_WaitForPlayersLabel.Visible := False;
      Game_Start;
      end;
   end;
end;

procedure TMainform.MainMenu_Connection_Client_SessionListBoxDblClick(
  Sender: TObject);
begin
if (MainMenu_Connection_Client_SessionListBox.ItemIndex = -1) then
   exit;
Game_Connect;
end;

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

procedure TMainform.DXPlayMessage(Sender: TObject; From: TDXPlayPlayer;
  Data: Pointer; DataSize: Integer);
var s         : String;
    tmpInt    : Integer;
    tmpStrLst : TStringList;
begin
case DXPlayMessageType(Data) of
     DX_CHATMESSAGE : begin
                      if (TDXMessage(Data^).Len <= 0) then
                         s := ''
                      else
                         begin
                         SetLength(s, TDXMessage(Data^).Len);
                         StrLCopy(PChar(s), @TDXMessage(Data^).c, Length(s));

                         //ChatMessagePanel_MessageList.Items.Add(From.Name + ': ' + s);
                         end;
                      end;
     DX_MAXPLAYERS  : begin
                      if (TDXMessage(Data^).Len <= 0) then
                         exit;
                      SetLength(s, TDXMessage(Data^).Len);
                      StrLCopy(PChar(s), @TDXMessage(Data^).c, Length(s));

                      DXPlay.MaxPlayers := StrToInt(s);
                      if ((s = '0') and (MainMenu_Connection_WaitForPlayersLabel.Visible)) then
                         begin
                         MainMenu_Connection_WaitForPlayersLabel.Visible := False;
                         end;
                      end;
     DX_PLAYERINDEX : begin
                      if (TDXMessage(Data^).Len <= 0) then
                         exit;
                      SetLength(s, TDXMessage(Data^).Len);
                      StrLCopy(PChar(s), @TDXMessage(Data^).c, Length(s));

                      if (s <> '-1') then
                         iLocalPlayer := StrToInt(s);
                      end;
     DX_PLAYERHOME : begin
                     if (TDXMessage(Data^).Len <= 0) then
                        exit;
                     SetLength(s, TDXMessage(Data^).Len);
                     StrLCopy(PChar(s), @TDXMessage(Data^).c, Length(s));

                     if (s <> '-1') then
                        begin
                        Game_Set_HomePlanet(StrToInt(s));
                        end;
                     end;
     DX_STARTGAME : begin
                    Game_Start;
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
     DX_BUILDINGS_REQUEST : begin
                            if (TDXMessage(Data^).Len <= 0) then
                               exit;
                            SetLength(s, TDXMessage(Data^).Len);
                            StrLCopy(PChar(s), @TDXMessage(Data^).c, Length(s));

                            tmpStrLst := Net_ParseDXMessage(s);

                            end;
end;
end;

procedure TMainform.MoviePanel_DisplayClick(Sender: TObject);
begin
Game_MovieNext;
end;

procedure TMainform.MoviePanelClick(Sender: TObject);
begin
Game_MovieNext;
end;

procedure TMainform.MovieTimerTimer(Sender: TObject);
begin
if (MediaPlayer.Position >= MediaPlayer.EndPos) then
   Game_MovieNext;
end;

procedure TMainform.MoviePanelResize(Sender: TObject);
begin
MediaPlayer.DisplayRect := MoviePanel.ClientRect;
end;

procedure TPlanet.Create;
begin
PDiscovered := False;
PPropertyOf := 0;
BuildMenuIndex := -1;
iSelectedBuilding := -1;
lBuildingList := TList.Create;
lShipList := TList.Create;
lShipSelectionList := TList.Create;
lShotList := TList.Create;
ShipMenuIndex := 0;
Visited := False;
end;

procedure TPlanet.ProcessShots;
var i: Integer;
    Source: Integer;
    Target: Integer;
begin
if (lShotList = nil) then
   lShotList := TList.Create;

for i := lShotList.Count - 1 downto 0  do
    begin
    PShot(lShotList.Items[i]).X := Round(PShot(lShotList.Items[i]).X + PShot(lShotList.Items[i]).DX * PShot(lShotList.Items[i]).Speed);   // Verdoppelt die Schussgeschwindigkeit
    PShot(lShotList.Items[i]).Y := Round(PShot(lShotList.Items[i]).Y + PShot(lShotList.Items[i]).DY * PShot(lShotList.Items[i]).Speed);   // Verdoppelt die Schussgeschwindigkeit
    PShot(lShotList.Items[i]).Range := PShot(lShotList.Items[i]).Range - Round(sqrt(sqr(PShot(lShotList.Items[i]).DX * PShot(lShotList.Items[i]).Speed) + sqr(PShot(lShotList.Items[i]).DY * PShot(lShotList.Items[i]).Speed)));
    if PShot(lShotList.Items[i]).Range <= 0 then
       begin
       try
       Source := PShot(lShotList.Items[i]).Source;
       Target := PShip(lShipList.Items[Source]).Target;
       if (Target < 10000) then
          if (PShip(lShipList.Items[Target]).InRange(PShot(lShotList.Items[i]).X div TILESIZE, PShot(lShotList.Items[i]).Y div TILESIZE, 0)) then
             PShip(lShipList.Items[PShip(lShipList.Items[PShot(lShotList.Items[i]).Source]).Target]).HitPoints := PShip(lShipList.Items[PShip(lShipList.Items[PShot(lShotList.Items[i]).Source]).Target]).HitPoints - PShip(lShipList.Items[PShot(lShotList.Items[i]).Source]).Damage;
       except
       end;
       lShotList.Delete(i);
       end;
    end;
end;

procedure TMainform.GamePanel_MenuItem1Click(Sender: TObject);
begin
iMenuIndex := 1;
Game_Menu_Show;
end;

procedure TMainform.FormResize(Sender: TObject);
begin
TechTree_Build;
Game_ResizeInterface;
Interface_Refresh_Buildings;
Interface_Refresh_Ships;
end;

procedure TMainform.GamePanel_InterfaceBottomRegister_Image1Click(
  Sender: TObject);
var i: Integer;
begin
activeInterfaceTab := GamePanel_InterfaceBottom_Buildings;

for i := 0 to MAX_INTERFACE_ITEMS do
    begin
    if (InterfaceItem_Border[i] <> nil) then
       begin
       InterfaceItem_Border[i].Parent := activeInterfaceTab;
       InterfaceItem_Border[i].SendToBack;
       end;
    end;

Interface_Refresh_Buildings;

GamePanel_InterfaceBottomRegister_Image1.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_active.bmp');
GamePanel_InterfaceBottomRegister_Image2.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottomRegister_Image3.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottom_Buildings.BringToFront;
end;

procedure TMainform.GamePanel_InterfaceBottomRegister_Image2Click(
  Sender: TObject);
var i: Integer;
begin
activeInterfaceTab := GamePanel_InterfaceBottom_Ships;

for i := 0 to MAX_INTERFACE_ITEMS do
    begin
    if (InterfaceItem_Border[i] <> nil) then
       begin
       InterfaceItem_Border[i].Parent := activeInterfaceTab;
       InterfaceItem_Border[i].SendToBack;
       end;
    end;

Interface_Refresh_Ships;

GamePanel_InterfaceBottomRegister_Image1.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottomRegister_Image2.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_active.bmp');
GamePanel_InterfaceBottomRegister_Image3.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottom_Ships.BringToFront;
end;

procedure TMainform.GamePanel_InterfaceBottomRegister_Image3Click(
  Sender: TObject);
begin
activeInterfaceTab := GamePanel_InterfaceBottom_Research;

GamePanel_InterfaceBottomRegister_Image1.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottomRegister_Image2.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_inactive.bmp');
GamePanel_InterfaceBottomRegister_Image3.Picture.LoadFromFile(sPathname + FOLDER_DATA + FOLDER_IMAGES + FOLDER_INTERFACE + 'interface_bottom_register_active.bmp');
GamePanel_InterfaceBottom_Research.BringToFront;
end;

procedure TMainform.PlanetMouseDown(Sender: TObject; Button: TMouseButton;
   Shift: TShiftState; X, Y: Integer);
var i, tmpInt: Integer;
begin
iMouseSX := X;
iMouseSY := Y;
iMouseX := ((X + Game.Planet[iActivePlanet].Planet_StartX) div TILESIZE);
iMouseY := ((Y + Game.Planet[iActivePlanet].Planet_StartY) div TILESIZE);

if (Button = mbLeft) then
   begin
   bLeftMouseDown := True;
   iLeftMouseX := iMouseX;
   iLeftMouseY := iMouseY;

   // Prüfe ob auf ein Gebäude geklickt wurde
   //Game.Planet[iActivePlanet].iSelectedBuilding := Game_Building_AtPos(iMouseX, iMouseY);
   Game_Select(iMouseX, iMouseY);
   // Wenn nicht...
   if (Game.Planet[iActivePlanet].iSelectedBuilding = -1) then
      begin
      if (Game.Planet[iActivePlanet].BuildMenuIndex <> -1) then
         begin
         Game_Building_Create(iActivePlanet, iLocalPlayer, Game.Planet[iActivePlanet].BuildMenuIndex, iMouseX, iMouseY);
         //Game.Planet[iActivePlanet].BuildMenuIndex := -1;
         end
      else
      if (Game.Planet[iActivePlanet].ShipMenuIndex <> -1) then
         begin
         Game_Ship_Create(iActivePlanet, iLocalPlayer, iMouseX, iMouseY, ShipList.Items[Game.Planet[iActivePlanet].ShipMenuIndex].DisplayName);
         //Game.Planet[iActivePlanet].ShipMenuIndex := -1;
         end;
      end;
{   else
      begin
      if (Game.Planet[iActivePlanet].lShipSelectionList = nil) then
         Game.Planet[iActivePlanet].lShipSelectionList := TList.Create;
      Game.Planet[iActivePlanet].lShipSelectionList.Clear;
      end;
}

   end;

if (Button = mbRight) then
   begin
   Game.Planet[iActivePlanet].BuildMenuIndex := -1;
   iMouseMode := MODE_MOVE;
   case iMouseMode of
     MODE_MOVE : begin
                 tmpInt := Game_Ship_AtPos(iMouseX, iMouseY, True);
                 if (tmpInt = -1) then
                    begin
                    tmpInt := Game_Building_AtPos(iMouseX, iMouseY);
                    if (tmpInt = -1) then
                       begin
                       //Game.Planet[iActivePlanet].iSelectedBuilding := -1;
                       if (Game.Planet[iActivePlanet].lShipSelectionList <> nil) then
                          for i := 0 to Game.Planet[iActivePlanet].lShipSelectionList.Count - 1 do
                              if (PShip(Game.Planet[iActivePlanet].lShipList.Items[Integer(Game.Planet[iActivePlanet].lShipSelectionList[i])]).Owner = iLocalPlayer) then
                                 PShip(Game.Planet[iActivePlanet].lShipList.Items[Integer(Game.Planet[iActivePlanet].lShipSelectionList[i])]).MoveTo(iMouseX, iMouseY);
                       end;
                    end
                 else
                    begin
                    if (PShip(Game.Planet[iActivePlanet].lShipList.Items[tmpInt]).Owner = iLocalPlayer) then
                       begin
                       Game.Planet[iActivePlanet].iSelectedBuilding := -1;
                       end
                    else
                       begin
                       if (Game.Planet[iActivePlanet].lShipSelectionList <> nil) then
                          for i := 0 to Game.Planet[iActivePlanet].lShipSelectionList.Count - 1 do
                              if (PShip(Game.Planet[iActivePlanet].lShipList.Items[Integer(Game.Planet[iActivePlanet].lShipSelectionList[i])]).Owner = iLocalPlayer) then
                                 PShip(Game.Planet[iActivePlanet].lShipList.Items[Integer(Game.Planet[iActivePlanet].lShipSelectionList[i])]).Attack(tmpInt);
//                       b_Attacking := True;
                       end;
                    end;
                 end;
   end;
   end;
end;

procedure TMainform.PlanetMouseMove(Sender: TObject; Shift: TShiftState; X,
   Y: Integer);
begin
iMouseSX := X;
iMouseSY := Y;
iMouseX := ((X + Game.Planet[iActivePlanet].Planet_StartX) div TILESIZE);
iMouseY := ((Y + Game.Planet[iActivePlanet].Planet_StartY) div TILESIZE);
end;

procedure TMainform.PlanetMouseUp(Sender: TObject; Button: TMouseButton;
   Shift: TShiftState; X, Y: Integer);
begin
if (Game.Planet[iActivePlanet].iSelectedBuilding <> -1) then
   exit;
if (Game.Planet[iActivePlanet].BuildMenuIndex <> -1) then
   begin
   Game.Planet[iActivePlanet].BuildMenuIndex := -1;
   exit;
   end;
if (Game.Planet[iActivePlanet].ShipMenuIndex <> -1) then
   begin
   Game.Planet[iActivePlanet].ShipMenuIndex := -1;
   exit;
   end;

Game_Ship_MultiSelect(iLeftMouseX, iLeftMouseY, iMouseX, iMouseY);
end;

procedure TMainform.PlanetInterfaceItem_BuildingsClick(Sender: TObject);
begin
Game.Planet[iActivePlanet].BuildMenuIndex := TComponent(Sender).Tag;
end;

procedure TMainform.PlanetInterfaceItem_ShipsClick(Sender: TObject);
begin
Game.Planet[iActivePlanet].ShipMenuIndex := TComponent(Sender).Tag;
end;

procedure TMainform.SpinEdit3Change(Sender: TObject);
begin
iLocalPlayer := SpinEdit3.Value;
end;

procedure TMainform.GamePanel_InterfaceBottom_Buildings_ScrollLeftMouseDown(Sender: TObject;
  Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
GamePanel_InterfaceBottom_Buildings_ScrollLeft.UseImage := True;
if (Interface_StartIndex > 0) then
   begin
   dec(Interface_StartIndex);
   Interface_Refresh_Buildings;
   end;
end;

procedure TMainform.GamePanel_InterfaceBottom_Buildings_ScrollLeftMouseUp(Sender: TObject;
  Button: TMouseButton; Shift: TShiftState; X, Y: Integer);
begin
GamePanel_InterfaceBottom_Buildings_ScrollLeft.UseImage := False;
end;

procedure TMainform.GamePanel_InterfaceBottom_Buildings_ScrollRightMouseDown(
  Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
  Y: Integer);
begin
GamePanel_InterfaceBottom_Buildings_ScrollRight.UseImage := True;
if (Interface_StartIndex < BuildingList.Items.Count - GamePanel_InterfaceBottom_Buildings.Tag) then
   begin
   inc(Interface_StartIndex);
   Interface_Refresh_Buildings;
   end;
end;

procedure TMainform.GamePanel_InterfaceBottom_Buildings_ScrollRightMouseUp(
  Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
  Y: Integer);
begin
GamePanel_InterfaceBottom_Buildings_ScrollRight.UseImage := False;
end;

procedure TMainform.GamePanel_InterfaceBottom_Ships_ScrollLeftMouseDown(
  Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
  Y: Integer);
begin
GamePanel_InterfaceBottom_Ships_ScrollLeft.UseImage := True;
if (Interface_StartIndex > 0) then
   begin
   dec(Interface_StartIndex);
   Interface_Refresh_Ships;
   end;
end;

procedure TMainform.GamePanel_InterfaceBottom_Ships_ScrollLeftMouseUp(
  Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
  Y: Integer);
begin
GamePanel_InterfaceBottom_Ships_ScrollLeft.UseImage := False;
end;

procedure TMainform.GamePanel_InterfaceBottom_Ships_ScrollRightMouseDown(
  Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
  Y: Integer);
begin
GamePanel_InterfaceBottom_Ships_ScrollRight.UseImage := True;
if (Interface_StartIndex < ShipList.Items.Count - GamePanel_InterfaceBottom_Ships.Tag) then
   begin
   inc(Interface_StartIndex);
   Interface_Refresh_Ships;
   end;
end;

procedure TMainform.GamePanel_InterfaceBottom_Ships_ScrollRightMouseUp(
  Sender: TObject; Button: TMouseButton; Shift: TShiftState; X,
  Y: Integer);
begin
GamePanel_InterfaceBottom_Ships_ScrollRight.UseImage := False;
end;

procedure TMainform.GamePanel_MenuItem3Click(Sender: TObject);
begin
iViewMode := VIEW_GALAXY;
end;

procedure TMainform.FormKeyDown(Sender: TObject; var Key: Word;
  Shift: TShiftState);
begin
case Key of
     VK_ESCAPE: begin
                if (MovieTimer.Enabled) then
                   begin
                   Game_MovieStop;
                   end;
                end;
end;
end;

procedure TMainform.Label2Click(Sender: TObject);
begin
MainMenu_Settings.SendToBack;
end;

procedure TMainform.MainMenu_SettingsLabelClick(Sender: TObject);
begin
MainMenu_Settings.BringToFront;
end;

procedure TMainform.MainMenuResize(Sender: TObject);
begin
MainMenu_Panel.Left := (MainMenu.Width - MainMenu_Panel.Width) div 2;
MainMenu_Panel.Top := (MainMenu.Height - MainMenu_Panel.Height) div 2;
end;

procedure TMainform.GamePanel_Interface_Menu_ReturnLabelClick(Sender: TObject);
begin
Game_Menu_Hide;
end;

procedure TMainform.IE3HyperLink2Click(Sender: TObject);
begin
Close;
end;

end.

object Mainform: TMainform
  Left = 0
  Top = 0
  BorderIcons = [biSystemMenu, biMinimize]
  BorderStyle = bsSingle
  Caption = 'Ship Editor'
  ClientHeight = 408
  ClientWidth = 469
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'Tahoma'
  Font.Style = []
  Menu = MainMenu1
  OldCreateOrder = False
  OnCreate = FormCreate
  PixelsPerInch = 96
  TextHeight = 13
  object Image2: TImage
    Left = 9
    Top = 84
    Width = 144
    Height = 144
    Transparent = True
    OnDblClick = ShipImageDblClick
    OnMouseDown = ShipImageMouseDown
  end
  object Label1: TLabel
    Left = 8
    Top = 8
    Width = 27
    Height = 13
    Caption = 'Name'
    Transparent = True
  end
  object Bevel1: TBevel
    Left = 8
    Top = 83
    Width = 146
    Height = 146
  end
  object ShipImage: TImage
    Left = 9
    Top = 84
    Width = 144
    Height = 144
    Transparent = True
    OnDblClick = ShipImageDblClick
    OnMouseDown = ShipImageMouseDown
  end
  object Label2: TLabel
    Left = 8
    Top = 64
    Width = 16
    Height = 13
    Caption = 'Bild'
    Transparent = True
    WordWrap = True
  end
  object NameEdit: TEdit
    Left = 8
    Top = 24
    Width = 125
    Height = 21
    TabOrder = 0
  end
  object GroupBox1: TGroupBox
    Left = 163
    Top = 8
    Width = 305
    Height = 257
    Caption = 'Resoursen'
    TabOrder = 1
    object Label4: TLabel
      Left = 8
      Top = 75
      Width = 44
      Height = 13
      Caption = 'ben'#246'tigt:'
      Transparent = True
    end
    object Label5: TLabel
      Left = 8
      Top = 134
      Width = 53
      Height = 13
      Caption = 'produziert:'
      Transparent = True
    end
    object Label6: TLabel
      Left = 8
      Top = 203
      Width = 41
      Height = 13
      Caption = 'benutzt:'
      Transparent = True
    end
    object Label7: TLabel
      Left = 99
      Top = 19
      Width = 25
      Height = 13
      Caption = 'Eisen'
      Transparent = True
    end
    object Label8: TLabel
      Left = 137
      Top = 38
      Width = 28
      Height = 13
      Caption = 'Strom'
      Transparent = True
    end
    object Label9: TLabel
      Left = 175
      Top = 19
      Width = 36
      Height = 13
      Caption = 'Unused'
      Transparent = True
    end
    object Label10: TLabel
      Left = 213
      Top = 38
      Width = 59
      Height = 13
      Caption = 'Wasserstoff'
      Transparent = True
    end
    object Needed_Iron: TLabel
      Left = 99
      Top = 96
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Needed_Voltage: TLabel
      Left = 140
      Top = 96
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Needed_Water: TLabel
      Left = 181
      Top = 96
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Needed_Hydrogen: TLabel
      Left = 222
      Top = 96
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Produced_Iron: TLabel
      Left = 99
      Top = 160
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Produced_Voltage: TLabel
      Left = 140
      Top = 160
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Produced_Water: TLabel
      Left = 181
      Top = 160
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Produced_Hydrogen: TLabel
      Left = 222
      Top = 160
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Used_Iron: TLabel
      Left = 99
      Top = 224
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Used_Voltage: TLabel
      Left = 140
      Top = 224
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Used_Water: TLabel
      Left = 181
      Top = 224
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Used_Hydrogen: TLabel
      Left = 222
      Top = 224
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Label11: TLabel
      Left = 251
      Top = 19
      Width = 41
      Height = 13
      Caption = 'Nahrung'
      Transparent = True
    end
    object Needed_Food: TLabel
      Left = 264
      Top = 96
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Produced_Food: TLabel
      Left = 264
      Top = 160
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
    object Used_Food: TLabel
      Left = 264
      Top = 224
      Width = 18
      Height = 13
      Caption = '000'
      Transparent = True
      OnMouseDown = LabelMouseDown
    end
  end
  object GroupBox2: TGroupBox
    Left = 163
    Top = 272
    Width = 305
    Height = 113
    Caption = 'Eigenschaften'
    TabOrder = 2
    object Label12: TLabel
      Left = 20
      Top = 28
      Width = 62
      Height = 13
      Caption = 'AttackRange'
      Transparent = True
    end
    object Label13: TLabel
      Left = 20
      Top = 52
      Width = 39
      Height = 13
      Caption = 'Damage'
      Transparent = True
    end
    object Label14: TLabel
      Left = 163
      Top = 28
      Width = 42
      Height = 13
      Caption = 'Hitpoints'
      Transparent = True
    end
    object Label15: TLabel
      Left = 20
      Top = 76
      Width = 35
      Height = 13
      Caption = 'Frames'
      Transparent = True
    end
    object Label16: TLabel
      Left = 163
      Top = 52
      Width = 30
      Height = 13
      Caption = 'Speed'
      Transparent = True
    end
    object MoveAllowedCheckBox: TCheckBox
      Left = 163
      Top = 76
      Width = 98
      Height = 17
      Caption = 'Allow Movement'
      TabOrder = 0
    end
    object MaxSpeedEdit: TSpinEdit
      Left = 224
      Top = 51
      Width = 41
      Height = 22
      MaxValue = 0
      MinValue = 0
      TabOrder = 1
      Value = 0
    end
    object MaxHitpointsEdit: TSpinEdit
      Left = 224
      Top = 27
      Width = 41
      Height = 22
      MaxValue = 0
      MinValue = 0
      TabOrder = 2
      Value = 0
    end
    object MaxFramesEdit: TSpinEdit
      Left = 88
      Top = 75
      Width = 41
      Height = 22
      MaxValue = 0
      MinValue = 0
      TabOrder = 3
      Value = 0
    end
    object DamageEdit: TSpinEdit
      Left = 88
      Top = 51
      Width = 41
      Height = 22
      MaxValue = 0
      MinValue = 0
      TabOrder = 4
      Value = 0
    end
    object AttackRangeEdit: TSpinEdit
      Left = 88
      Top = 27
      Width = 41
      Height = 22
      MaxValue = 0
      MinValue = 0
      TabOrder = 5
      Value = 0
    end
  end
  object GroupBox3: TGroupBox
    Left = 0
    Top = 272
    Width = 161
    Height = 113
    Caption = 'Voraussetzungen'
    TabOrder = 3
    object SpeedButton1: TSpeedButton
      Left = 134
      Top = 19
      Width = 23
      Height = 22
      Caption = '+'
      Flat = True
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clWindowText
      Font.Height = -13
      Font.Name = 'Tahoma'
      Font.Style = [fsBold]
      ParentFont = False
      OnClick = SpeedButton1Click
    end
    object SpeedButton2: TSpeedButton
      Left = 134
      Top = 43
      Width = 23
      Height = 22
      Caption = '-'
      Flat = True
      Font.Charset = DEFAULT_CHARSET
      Font.Color = clWindowText
      Font.Height = -13
      Font.Name = 'Tahoma'
      Font.Style = [fsBold]
      ParentFont = False
      OnClick = SpeedButton2Click
    end
    object RequirementEdit: TEdit
      Left = 8
      Top = 20
      Width = 125
      Height = 21
      TabOrder = 0
    end
    object RequirementList: TListBox
      Left = 8
      Top = 40
      Width = 125
      Height = 65
      ItemHeight = 13
      TabOrder = 1
    end
  end
  object MainMenu1: TMainMenu
    Left = 144
    Top = 8
    object Datei1: TMenuItem
      Caption = '&Datei'
      object Neu1: TMenuItem
        Caption = '&Neu'
        ShortCut = 16462
        OnClick = Neu1Click
      end
      object ffnen1: TMenuItem
        Caption = #214'&ffnen'
        ShortCut = 16454
        OnClick = ffnen1Click
      end
      object Speichern1: TMenuItem
        Caption = '&Speichern'
        ShortCut = 16467
        OnClick = Speichern1Click
      end
      object N1: TMenuItem
        Caption = '-'
      end
      object Beenden1: TMenuItem
        Caption = 'B&eenden'
        OnClick = Beenden1Click
      end
    end
  end
  object OpenDlg: TOpenDialog
    DefaultExt = 'shp'
    Filter = 'Ships|*.shp'
    Left = 176
    Top = 8
  end
  object SaveDlg: TSaveDialog
    DefaultExt = 'shp'
    Filter = 'Ships|*.shp'
    Left = 208
    Top = 8
  end
  object OpenPictureDlg: TOpenPictureDialog
    Left = 240
    Top = 8
  end
end

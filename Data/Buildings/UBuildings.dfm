object Mainform: TMainform
  Left = 191
  Top = 105
  BorderIcons = [biSystemMenu, biMinimize]
  BorderStyle = bsSingle
  Caption = 'Buildings Editor'
  ClientHeight = 305
  ClientWidth = 487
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
  object Label1: TLabel
    Left = 8
    Top = 8
    Width = 27
    Height = 13
    Caption = 'Name'
    Transparent = True
    WordWrap = True
  end
  object Label3: TLabel
    Left = 8
    Top = 192
    Width = 71
    Height = 13
    Caption = 'Voraussetzung'
    Transparent = True
    WordWrap = True
  end
  object SpeedButton1: TSpeedButton
    Left = 134
    Top = 208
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
    Top = 232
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
  object Label13: TLabel
    Left = 176
    Top = 8
    Width = 108
    Height = 13
    Caption = 'Produktionszeit (in ms)'
    Transparent = True
  end
  object NameEdit: TEdit
    Left = 8
    Top = 27
    Width = 125
    Height = 21
    TabOrder = 0
  end
  object RequirementList: TListBox
    Left = 8
    Top = 232
    Width = 125
    Height = 65
    ItemHeight = 13
    TabOrder = 1
  end
  object RequirementEdit: TEdit
    Left = 8
    Top = 209
    Width = 125
    Height = 21
    TabOrder = 2
  end
  object GroupBox1: TGroupBox
    Left = 176
    Top = 40
    Width = 305
    Height = 257
    Caption = 'Resoursen'
    TabOrder = 3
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
    object Needed_Titan: TLabel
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
    object Produced_Titan: TLabel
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
    object Used_Titan: TLabel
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
  object ExtendsEmpireCheckBox: TCheckBox
    Left = 8
    Top = 140
    Width = 95
    Height = 17
    Caption = 'ExtendsEmpire'
    TabOrder = 4
    OnClick = ExtendsEmpireCheckBoxClick
  end
  object SendTransporterCheckBox: TCheckBox
    Left = 8
    Top = 160
    Width = 100
    Height = 17
    Caption = 'SendTransporter'
    TabOrder = 5
    OnClick = SendTransporterCheckBoxClick
  end
  object ProductionDurationEdit: TSpinEdit
    Left = 304
    Top = 8
    Width = 65
    Height = 22
    MaxValue = 50000
    MinValue = 0
    TabOrder = 6
    Value = 8000
  end
  object Button1: TButton
    Left = 8
    Top = 64
    Width = 75
    Height = 25
    Caption = '&Gr'#246#223'e'
    TabOrder = 7
    OnClick = Button1Click
  end
  object MainMenu1: TMainMenu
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
    DefaultExt = 'bld'
    Filter = 'Building|*.bld'
    Title = #214'ffnen...'
    Left = 32
  end
  object SaveDlg: TSaveDialog
    DefaultExt = 'bld'
    Filter = 'Building|*.bld'
    Title = 'Speichern...'
    Left = 64
  end
  object OpenPictureDlg: TOpenPictureDialog
    Left = 96
  end
end

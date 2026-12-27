object SizeForm: TSizeForm
  Left = 0
  Top = 0
  BorderStyle = bsToolWindow
  Caption = 'Gr'#246#223'e'
  ClientHeight = 192
  ClientWidth = 192
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'Tahoma'
  Font.Style = []
  OldCreateOrder = False
  OnKeyDown = FormKeyDown
  OnShow = FormShow
  PixelsPerInch = 96
  TextHeight = 13
  object GraficImage: TImage
    Left = 0
    Top = 0
    Width = 192
    Height = 192
    Align = alClient
  end
  object SizeImage: TImage
    Left = 0
    Top = 0
    Width = 192
    Height = 192
    Align = alClient
    PopupMenu = PopupMenu1
    Transparent = True
    OnMouseDown = SizeImageMouseDown
  end
  object PopupMenu1: TPopupMenu
    Left = 40
    Top = 40
    object Bild1: TMenuItem
      Caption = '&Bild...'
      OnClick = Bild1Click
    end
  end
end

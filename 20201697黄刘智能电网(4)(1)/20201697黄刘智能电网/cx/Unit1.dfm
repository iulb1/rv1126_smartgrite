object MainForm: TMainForm
  Left = 333
  Top = 307
  Width = 1034
  Height = 483
  Caption = 'MainForm'
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'MS Sans Serif'
  Font.Style = []
  OldCreateOrder = False
  OnCreate = FormCreate
  OnDestroy = FormDestroy
  PixelsPerInch = 96
  TextHeight = 13
  object lab_SvrAddr: TLabel
    Left = 8
    Top = 16
    Width = 63
    Height = 13
    Caption = #26381#21153#22120#22320#22336':'
  end
  object lab_SvrPort: TLabel
    Left = 8
    Top = 40
    Width = 63
    Height = 13
    Caption = #26381#21153#22120#31471#21475':'
  end
  object lab_LocalPort: TLabel
    Left = 16
    Top = 80
    Width = 51
    Height = 13
    Caption = #26412#22320#31471#21475':'
  end
  object Label2: TLabel
    Left = 32
    Top = 104
    Width = 39
    Height = 13
    Caption = #29992#25143#21517':'
  end
  object lab_Password: TLabel
    Left = 40
    Top = 128
    Width = 27
    Height = 13
    Caption = #23494#30721':'
  end
  object lab_Type: TLabel
    Left = 16
    Top = 144
    Width = 51
    Height = 13
    Caption = #32456#31471#31867#22411':'
  end
  object Label1: TLabel
    Left = 16
    Top = 184
    Width = 121
    Height = 13
    Caption = #22312#32447#23458#25143#31471#21015#34920
  end
  object chat: TLabel
    Left = 216
    Top = 8
    Width = 49
    Height = 13
    Caption = #32842#22825
  end
  object Label3: TLabel
    Left = 488
    Top = 8
    Width = 65
    Height = 21
    Caption = #26412#22320#20018#21475
  end
  object Label4: TLabel
    Left = 752
    Top = 16
    Width = 24
    Height = 13
    Caption = #25220#34920
  end
  object Label5: TLabel
    Left = 752
    Top = 40
    Width = 54
    Height = 13
    Caption = #25220#34920#22320#22336' :'
  end
  object Label6: TLabel
    Left = 896
    Top = 64
    Width = 99
    Height = 13
    Caption = '                                 '
  end
  object edt_SvrPort: TEdit
    Left = 88
    Top = 32
    Width = 49
    Height = 21
    TabOrder = 0
    Text = '1969'
  end
  object edt_LcoalPort: TEdit
    Left = 88
    Top = 72
    Width = 49
    Height = 21
    TabOrder = 1
    Text = '22414'
  end
  object edt_UserName: TEdit
    Left = 88
    Top = 96
    Width = 81
    Height = 21
    TabOrder = 2
    Text = 'myself'
  end
  object edt_Password: TEdit
    Left = 88
    Top = 120
    Width = 89
    Height = 21
    PasswordChar = '*'
    TabOrder = 3
    Text = '123456'
  end
  object comb_type: TComboBox
    Left = 88
    Top = 144
    Width = 81
    Height = 21
    ItemHeight = 13
    TabOrder = 4
    Text = #19978#20301#26426#29992#25143
  end
  object lst_UserInfo: TListBox
    Left = 16
    Top = 208
    Width = 169
    Height = 201
    ItemHeight = 13
    TabOrder = 5
  end
  object btn_Login: TButton
    Left = 152
    Top = 8
    Width = 57
    Height = 25
    Caption = #30331#24405
    TabOrder = 6
    OnClick = btn_LoginClick
  end
  object edt_SendMsg: TEdit
    Left = 216
    Top = 416
    Width = 201
    Height = 21
    TabOrder = 7
  end
  object Button1: TButton
    Left = 424
    Top = 416
    Width = 49
    Height = 25
    Caption = #21457#36865
    TabOrder = 8
    OnClick = Button1Click
  end
  object edt_ip: TEdit
    Left = 88
    Top = 8
    Width = 57
    Height = 21
    TabOrder = 9
    Text = '192.168.187.102'
  end
  object re_Content: TRichEdit
    Left = 216
    Top = 32
    Width = 257
    Height = 377
    Font.Charset = GB2312_CHARSET
    Font.Color = clWindowText
    Font.Height = -11
    Font.Name = 'MS Sans Serif'
    Font.Style = []
    ParentFont = False
    TabOrder = 10
  end
  object btn_SerialPort: TButton
    Left = 480
    Top = 40
    Width = 65
    Height = 25
    Caption = #25171#24320#20018#21475
    TabOrder = 11
    OnClick = btn_SerialPortClick
  end
  object edt_Com: TEdit
    Left = 552
    Top = 40
    Width = 41
    Height = 21
    TabOrder = 12
    Text = 'COM2'
  end
  object edt_boundrate: TEdit
    Left = 600
    Top = 40
    Width = 41
    Height = 21
    TabOrder = 13
    Text = '2400'
  end
  object cb_PARITY: TComboBox
    Left = 648
    Top = 40
    Width = 57
    Height = 21
    ItemHeight = 13
    TabOrder = 14
    Text = #22855#26657#39564
  end
  object edt_testCode: TEdit
    Left = 480
    Top = 384
    Width = 257
    Height = 21
    TabOrder = 15
    Text = '68 40 74 01 10 92 21 68 11 04 33 34 34 35 2D 16'
  end
  object btn_SPTest: TButton
    Left = 656
    Top = 416
    Width = 73
    Height = 25
    Caption = #27979#35797
    TabOrder = 16
    OnClick = btn_SPTestClick
  end
  object re_SerialContent: TRichEdit
    Left = 480
    Top = 72
    Width = 257
    Height = 305
    Font.Charset = GB2312_CHARSET
    Font.Color = clWindowText
    Font.Height = -11
    Font.Name = 'MS Sans Serif'
    Font.Style = []
    ParentFont = False
    TabOrder = 17
  end
  object cb_elcAddr: TComboBox
    Left = 816
    Top = 32
    Width = 113
    Height = 21
    ItemHeight = 13
    TabOrder = 18
    Text = '219210017440 '
  end
  object ComboBox2: TComboBox
    Left = 752
    Top = 64
    Width = 137
    Height = 21
    ItemHeight = 13
    TabOrder = 19
    Text = #24403#21069#27491#21521#26377#21151#24635#30005#33021
  end
  object Button2: TButton
    Left = 936
    Top = 32
    Width = 57
    Height = 25
    Caption = #35835#21462
    TabOrder = 20
    OnClick = Button2Click
  end
  object RichEdit1: TRichEdit
    Left = 752
    Top = 96
    Width = 249
    Height = 337
    Font.Charset = GB2312_CHARSET
    Font.Color = clWindowText
    Font.Height = -11
    Font.Name = 'MS Sans Serif'
    Font.Style = []
    ParentFont = False
    TabOrder = 21
  end
end

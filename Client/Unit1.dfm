object Form1: TForm1
  Left = 307
  Top = 162
  Width = 897
  Height = 536
  Caption = #19978#28023#30005#21147#22823#23398'-'#36890#20449#24037#31243#31995
  Color = clBtnFace
  Font.Charset = DEFAULT_CHARSET
  Font.Color = clWindowText
  Font.Height = -11
  Font.Name = 'MS Sans Serif'
  Font.Style = []
  OldCreateOrder = False
  OnClose = FormClose
  OnCreate = FormCreate
  OnDestroy = FormDestroy
  OnResize = FormResize
  PixelsPerInch = 96
  TextHeight = 13
  object PageControl1: TPageControl
    Left = 0
    Top = 0
    Width = 881
    Height = 497
    ActivePage = TabSheet1
    Align = alClient
    Style = tsFlatButtons
    TabIndex = 0
    TabOrder = 0
    object TabSheet1: TTabSheet
      Caption = #36828#31243#21151#33021
      object Panel2: TPanel
        Left = 0
        Top = 0
        Width = 209
        Height = 466
        Align = alLeft
        Caption = 'Panel2'
        TabOrder = 0
        object Panel3: TPanel
          Left = 1
          Top = 49
          Width = 207
          Height = 416
          Align = alClient
          Caption = 'Panel3'
          TabOrder = 0
          object clbUsers: TListBox
            Left = 1
            Top = 25
            Width = 205
            Height = 390
            Align = alClient
            BevelOuter = bvNone
            ItemHeight = 13
            TabOrder = 0
          end
          object pnSetup: TPanel
            Left = 17
            Top = 49
            Width = 205
            Height = 403
            BevelOuter = bvLowered
            TabOrder = 1
            Visible = False
            object Label1: TLabel
              Left = 8
              Top = 24
              Width = 81
              Height = 13
              AutoSize = False
              Caption = #26381#21153#22120#22320#22336':'
            end
            object Label2: TLabel
              Left = 8
              Top = 48
              Width = 81
              Height = 13
              AutoSize = False
              Caption = #26381#21153#22120#31471#21475':'
            end
            object Label3: TLabel
              Left = 35
              Top = 128
              Width = 57
              Height = 13
              AutoSize = False
              Caption = #29992#25143#21517':'
            end
            object Label4: TLabel
              Left = 22
              Top = 152
              Width = 57
              Height = 13
              Alignment = taRightJustify
              AutoSize = False
              Caption = #23494#30721':'
            end
            object Label5: TLabel
              Left = 16
              Top = 104
              Width = 64
              Height = 13
              Alignment = taRightJustify
              AutoSize = False
              Caption = #26412#22320#31471#21475':'
            end
            object Label9: TLabel
              Left = 88
              Top = 74
              Width = 93
              Height = 13
              Caption = '-------------------------------'
            end
            object Label13: TLabel
              Left = 16
              Top = 176
              Width = 60
              Height = 13
              Caption = #32456#31471#31867#22411#65306
            end
            object edServerIP: TEdit
              Left = 96
              Top = 21
              Width = 81
              Height = 21
              TabOrder = 0
              Text = '127.0.0.1'
            end
            object edServerPort: TEdit
              Left = 96
              Top = 45
              Width = 57
              Height = 21
              Color = clWhite
              Font.Charset = DEFAULT_CHARSET
              Font.Color = clNone
              Font.Height = -11
              Font.Name = 'MS Sans Serif'
              Font.Style = []
              ParentFont = False
              TabOrder = 1
              Text = '1969'
            end
            object edUserName: TEdit
              Left = 96
              Top = 125
              Width = 81
              Height = 21
              TabOrder = 2
              Text = 'JIA'
            end
            object edUserPwd: TEdit
              Left = 96
              Top = 149
              Width = 81
              Height = 21
              PasswordChar = '*'
              TabOrder = 3
              Text = 'mypssword'
            end
            object edLocalPort: TEdit
              Left = 96
              Top = 101
              Width = 57
              Height = 21
              TabOrder = 4
              Text = '2000'
            end
            object cbDeviceType: TComboBox
              Left = 96
              Top = 176
              Width = 81
              Height = 21
              ItemHeight = 13
              ItemIndex = 0
              TabOrder = 5
              Text = #19978#20301#26426#29992#25143
              Items.Strings = (
                #19978#20301#26426#29992#25143
                #30005#34920#35774#22791)
            end
            object Button2: TButton
              Left = 96
              Top = 232
              Width = 75
              Height = 25
              Caption = #30830#23450
              TabOrder = 6
              OnClick = Button2Click
            end
          end
          object Panel7: TPanel
            Left = 1
            Top = 1
            Width = 205
            Height = 24
            Align = alTop
            BevelInner = bvLowered
            BevelOuter = bvNone
            Caption = #22312#32447#23458#25143#31471#21015#34920
            TabOrder = 2
          end
        end
        object Panel4: TPanel
          Left = 1
          Top = 1
          Width = 207
          Height = 48
          Align = alTop
          BevelInner = bvLowered
          BevelOuter = bvLowered
          TabOrder = 1
          OnDblClick = Panel4DblClick
          object btLogin: TButton
            Left = 24
            Top = 12
            Width = 59
            Height = 25
            Caption = #30331#24405
            TabOrder = 0
            OnClick = btLoginClick
          end
          object Button1: TButton
            Left = 88
            Top = 12
            Width = 57
            Height = 25
            Caption = #35774#32622'...'
            TabOrder = 1
            OnClick = Button1Click
          end
        end
      end
      object PageControl2: TPageControl
        Left = 209
        Top = 0
        Width = 664
        Height = 466
        ActivePage = TabSheet4
        Align = alClient
        TabIndex = 1
        TabOrder = 1
        object TabSheet3: TTabSheet
          Caption = #32842#22825
          object Panel1: TPanel
            Left = 0
            Top = 0
            Width = 656
            Height = 438
            Align = alClient
            Caption = 'Panel1'
            TabOrder = 0
            object mmMsg: TMemo
              Left = 1
              Top = 1
              Width = 654
              Height = 395
              Align = alClient
              BevelInner = bvNone
              ScrollBars = ssBoth
              TabOrder = 0
            end
            object Panel5: TPanel
              Left = 1
              Top = 396
              Width = 654
              Height = 41
              Align = alBottom
              BevelOuter = bvLowered
              Caption = 'Panel5'
              TabOrder = 1
              object edMsg: TEdit
                Left = 16
                Top = 12
                Width = 385
                Height = 21
                AutoSize = False
                TabOrder = 0
              end
              object Panel6: TPanel
                Left = 578
                Top = 1
                Width = 75
                Height = 39
                Align = alRight
                BevelOuter = bvNone
                TabOrder = 1
                object btTextSend: TButton
                  Left = 14
                  Top = 8
                  Width = 51
                  Height = 25
                  Caption = #21457#36865
                  TabOrder = 0
                  OnClick = btTextSendClick
                end
              end
            end
          end
        end
        object TabSheet4: TTabSheet
          Caption = #25220#34920
          ImageIndex = 1
          object mmMeter: TMemo
            Left = 0
            Top = 193
            Width = 656
            Height = 245
            Align = alClient
            TabOrder = 0
          end
          object pnMeterPannel: TPanel
            Left = 0
            Top = 0
            Width = 656
            Height = 193
            Align = alTop
            BevelOuter = bvLowered
            TabOrder = 1
            object Label6: TLabel
              Left = 16
              Top = 17
              Width = 65
              Height = 13
              AutoSize = False
              Caption = #30005#34920#22320#22336#65306
            end
            object lbMeterRes: TLabel
              Left = 392
              Top = 48
              Width = 153
              Height = 13
              AutoSize = False
              Caption = #35835#21462#30340#32467#26524' ....            '
            end
            object Label7: TLabel
              Left = 8
              Top = 68
              Width = 369
              Height = 13
              Caption = 
                '----------------------------------------------------------------' +
                '-----------------------------------------------------------'
            end
            object Label8: TLabel
              Left = 16
              Top = 88
              Width = 64
              Height = 13
              Caption = 'Modbus-RTU'
            end
            object ck2007: TCheckBox
              Left = 216
              Top = 14
              Width = 89
              Height = 17
              Caption = 'DLT645-2007'
              Checked = True
              State = cbChecked
              TabOrder = 0
              OnClick = ck2007Click
            end
            object btDlt645Read: TButton
              Left = 312
              Top = 40
              Width = 65
              Height = 25
              Caption = #35835#21462
              TabOrder = 1
              OnClick = btDlt645ReadClick
            end
            object cbDlt645Read: TComboBox
              Left = 88
              Top = 43
              Width = 217
              Height = 21
              ItemHeight = 13
              TabOrder = 2
              Text = 'cbDlt645Read'
            end
            object Button3: TButton
              Left = 96
              Top = 84
              Width = 145
              Height = 25
              Caption = 'A'#30456#30005#21387' ('#21333#30456#30005#34920')'
              TabOrder = 3
              OnClick = Button3Click
            end
            object edAddr: TComboBox
              Left = 88
              Top = 13
              Width = 113
              Height = 21
              ItemHeight = 13
              ItemIndex = 0
              TabOrder = 4
              Text = '219210017440  '
              Items.Strings = (
                '219210017440  '
                '202308266090')
            end
          end
        end
        object TabSheet2: TTabSheet
          Caption = 'ICM'
          ImageIndex = 2
          object PaintBoxICM: TPaintBox
            Left = 0
            Top = 49
            Width = 656
            Height = 389
            Align = alClient
          end
          object Panel9: TPanel
            Left = 0
            Top = 0
            Width = 656
            Height = 49
            Align = alTop
            TabOrder = 0
            object lbICMMsg: TLabel
              Left = 272
              Top = 16
              Width = 521
              Height = 13
              AutoSize = False
              Caption = 'lbICMMsg'
            end
            object Label10: TLabel
              Left = 24
              Top = 16
              Width = 209
              Height = 13
              AutoSize = False
              Caption = 'ICM20608'#65306' '#26495#19978'6'#36724#20256#24863#22120'     '
            end
            object btICMStart: TButton
              Left = 192
              Top = 8
              Width = 75
              Height = 25
              Caption = #36830#32493#35835#21462
              TabOrder = 0
              OnClick = btICMStartClick
            end
          end
        end
      end
    end
    object tsCommOp: TTabSheet
      Caption = #26412#22320#20018#21475
      ImageIndex = 2
      object Panel10: TPanel
        Left = 0
        Top = 393
        Width = 873
        Height = 73
        Align = alBottom
        BevelOuter = bvLowered
        TabOrder = 0
        object btOpenCom: TButton
          Left = 24
          Top = 8
          Width = 75
          Height = 25
          Caption = #25171#24320#20018#21475
          TabOrder = 0
          OnClick = btOpenComClick
        end
        object edComPort: TEdit
          Left = 112
          Top = 10
          Width = 49
          Height = 21
          TabOrder = 1
          Text = 'COM3'
        end
        object edComRate: TEdit
          Left = 165
          Top = 10
          Width = 60
          Height = 21
          TabOrder = 2
          Text = '9600'
        end
        object edComSendBox: TEdit
          Left = 24
          Top = 40
          Width = 537
          Height = 21
          TabOrder = 3
          Text = '68 40 74 01 10 92 21 68 11 04 33 34 34 35 2D 16 '
          OnMouseDown = edComSendBoxMouseDown
        end
        object cbHexSend: TCheckBox
          Left = 418
          Top = 12
          Width = 97
          Height = 17
          Caption = '16'#36827#21046#21457#36865
          Checked = True
          State = cbChecked
          TabOrder = 4
        end
        object cbHexShow: TCheckBox
          Left = 320
          Top = 12
          Width = 97
          Height = 17
          Caption = '16'#36827#21046#26174#31034
          Checked = True
          State = cbChecked
          TabOrder = 5
        end
        object Panel8: TPanel
          Left = 786
          Top = 1
          Width = 86
          Height = 71
          Align = alRight
          BevelOuter = bvNone
          TabOrder = 6
          object btComSend: TButton
            Left = 3
            Top = 37
            Width = 75
            Height = 25
            Caption = #21457#36865#27979#35797
            TabOrder = 0
            OnClick = btComSendClick
          end
        end
        object cbParity: TComboBox
          Left = 228
          Top = 11
          Width = 73
          Height = 21
          ItemHeight = 13
          ItemIndex = 1
          TabOrder = 7
          Text = #20598#26657#39564
          Items.Strings = (
            #26080#26657#39564
            #20598#26657#39564
            #22855#26657#39564)
        end
      end
      object mmComTest: TMemo
        Left = 0
        Top = 0
        Width = 873
        Height = 393
        Align = alClient
        Lines.Strings = (
          #36825#26159#20018#21475#25509#25910#26174#31034#26694
          '( '#22312#21457#36865#26694#20013' Ctr+'#40736#26631#21491#38190' '#21487#35745#31639#26657#39564#21644'CS )'
          '')
        TabOrder = 1
      end
    end
  end
  object tmrKeepLive: TTimer
    Enabled = False
    OnTimer = tmrKeepLiveTimer
    Left = 392
    Top = 8
  end
  object tmrReciever: TTimer
    Enabled = False
    Interval = 10
    OnTimer = tmrRecieverTimer
    Left = 360
    Top = 8
  end
  object tmrReadCom: TTimer
    Enabled = False
    Interval = 10
    OnTimer = tmrReadComTimer
    Left = 432
    Top = 8
  end
  object pmMenuCS: TPopupMenu
    Left = 464
    Top = 8
    object CS1: TMenuItem
      Caption = 'Checksum (CS)'
      OnClick = CS1Click
    end
    object CRC161: TMenuItem
      Caption = 'CRC16'
      OnClick = CRC161Click
    end
    object CRC1: TMenuItem
      Caption = '...'
    end
  end
  object tmrICMSender: TTimer
    Enabled = False
    Interval = 100
    OnTimer = tmrICMSenderTimer
    Left = 272
    Top = 160
  end
  object tmrICMPlot: TTimer
    Interval = 100
    OnTimer = tmrICMPlotTimer
    Left = 312
    Top = 160
  end
end

//---------------------------------------------------------------------------

#ifndef Unit1H
#define Unit1H
//---------------------------------------------------------------------------
#include <Classes.hpp>
#include <Controls.hpp>
#include <StdCtrls.hpp>
#include <Forms.hpp>
#include <ExtCtrls.hpp>
#include <ComCtrls.hpp>
#include <Menus.hpp>
#include <ImgList.hpp>
//---------------------------------------------------------------------------
class TForm1 : public TForm
{
__published:	// IDE-managed Components
        TPageControl *PageControl1;
        TTabSheet *TabSheet1;
        TTimer *tmrKeepLive;
        TTimer *tmrReciever;
        TPanel *Panel2;
        TPanel *Panel3;
        TListBox *clbUsers;
        TPanel *Panel4;
        TButton *btLogin;
        TPageControl *PageControl2;
        TTabSheet *TabSheet3;
        TTabSheet *TabSheet4;
        TPanel *Panel1;
        TMemo *mmMsg;
        TPanel *Panel5;
        TEdit *edMsg;
        TPanel *Panel6;
        TButton *btTextSend;
        TMemo *mmMeter;
        TLabel *Label6;
        TTimer *tmrReadCom;
        TTabSheet *tsCommOp;
        TPanel *Panel10;
        TButton *btOpenCom;
        TEdit *edComPort;
        TEdit *edComRate;
        TEdit *edComSendBox;
        TMemo *mmComTest;
        TCheckBox *cbHexSend;
        TCheckBox *cbHexShow;
        TPopupMenu *pmMenuCS;
        TMenuItem *CS1;
        TMenuItem *CRC1;
        TPanel *Panel8;
        TButton *btComSend;
        TPanel *pnSetup;
        TButton *Button1;
        TLabel *Label1;
        TLabel *Label2;
        TLabel *Label3;
        TLabel *Label4;
        TLabel *Label5;
        TLabel *Label9;
        TLabel *Label13;
        TEdit *edServerIP;
        TEdit *edServerPort;
        TEdit *edUserName;
        TEdit *edUserPwd;
        TEdit *edLocalPort;
        TComboBox *cbDeviceType;
        TButton *Button2;
        TCheckBox *ck2007;
        TButton *btDlt645Read;
        TComboBox *cbDlt645Read;
        TLabel *lbMeterRes;
        TComboBox *cbParity;
        TMenuItem *CRC161;
        TButton *Button3;
        TLabel *Label7;
        TLabel *Label8;
        TComboBox *edAddr;
        TPanel *pnMeterPannel;
        TPanel *Panel7;
        TTabSheet *TabSheet2;
        TTimer *tmrICMSender;
        TTimer *tmrICMPlot;
        TPanel *Panel9;
        TPaintBox *PaintBoxICM;
        TButton *btICMStart;
        TLabel *lbICMMsg;
        TLabel *Label10;
        void __fastcall btLoginClick(TObject *Sender);
        void __fastcall FormCreate(TObject *Sender);
        void __fastcall FormClose(TObject *Sender, TCloseAction &Action);
        void __fastcall tmrKeepLiveTimer(TObject *Sender);
        void __fastcall tmrRecieverTimer(TObject *Sender);
        void __fastcall btTextSendClick(TObject *Sender);
        void __fastcall FormResize(TObject *Sender);
        void __fastcall btOpenComClick(TObject *Sender);
        void __fastcall tmrReadComTimer(TObject *Sender);
        void __fastcall btComSendClick(TObject *Sender);
        void __fastcall edComSendBoxMouseDown(TObject *Sender,
          TMouseButton Button, TShiftState Shift, int X, int Y);
        void __fastcall CS1Click(TObject *Sender);
        void __fastcall Button1Click(TObject *Sender);
        void __fastcall Button2Click(TObject *Sender);
        void __fastcall ck2007Click(TObject *Sender);
        void __fastcall btDlt645ReadClick(TObject *Sender);
        void __fastcall CRC161Click(TObject *Sender);
        void __fastcall Button3Click(TObject *Sender);
        void __fastcall Panel4DblClick(TObject *Sender);
        void __fastcall btICMStartClick(TObject *Sender);
        void __fastcall tmrICMSenderTimer(TObject *Sender);
        void __fastcall tmrICMPlotTimer(TObject *Sender);
        void __fastcall FormDestroy(TObject *Sender);
private:	// User declarations
       TCanvas* m_canvas;
       HBITMAP  m_hBmp;
       HDC      m_hMemDc;
public:		// User declarations
        __fastcall TForm1(TComponent* Owner);
        void CreateMemCanvas(int width, int height);
        void ReleaseMemCanvas();


        void  Circle(int x,int y, int c );
        //
        void  ProcessPkt( int sock, char *buf, int len, char *ip, int port );
        void  init645Interface(int Ver);
        int   BuildDLT645( char *buf ) ;
};
//---------------------------------------------------------------------------
extern PACKAGE TForm1 *Form1;
//---------------------------------------------------------------------------
#endif

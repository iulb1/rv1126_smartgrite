//---------------------------------------------------------------------------

#ifndef Unit1H
#define Unit1H
//---------------------------------------------------------------------------
#define _WINSOCKAPI_ // 阻止包含winsock.h
#include <winsock2.h>



#include <Classes.hpp>
#include <Controls.hpp>
#include <StdCtrls.hpp>
#include <Forms.hpp>
#include <ScktComp.hpp>
#include <ComCtrls.hpp>
#include <vector>

#pragma comment(lib, "ws2_32.lib")
//---------------------------------------------------------------------------

class MyThread; //申明线程类
class SerialPort;

typedef void __fastcall(__closure *func)();

typedef struct
{
  int sid;
  String name;
}stUserInfo;

typedef struct
{
   int sid;
   String cmd_meter;
}stMeter;

class TMainForm : public TForm
{
__published:	// IDE-managed Components
        TLabel *lab_SvrAddr;
        TLabel *lab_SvrPort;
        TEdit *edt_SvrPort;
        TLabel *lab_LocalPort;
        TLabel *Label2;
        TEdit *edt_LcoalPort;
        TEdit *edt_UserName;
        TLabel *lab_Password;
        TEdit *edt_Password;
        TLabel *lab_Type;
        TComboBox *comb_type;
        TLabel *Label1;
        TListBox *lst_UserInfo;
        TButton *btn_Login;
        TLabel *chat;
        TEdit *edt_SendMsg;
        TButton *Button1;
        TEdit *edt_ip;
        TRichEdit *re_Content;
        TLabel *Label3;
        TButton *btn_SerialPort;
        TEdit *edt_Com;
        TEdit *edt_boundrate;
        TComboBox *cb_PARITY;
        TEdit *edt_testCode;
        TButton *btn_SPTest;
        TRichEdit *re_SerialContent;
        TLabel *Label4;
        TComboBox *cb_elcAddr;
        TLabel *Label5;
        TComboBox *ComboBox2;
        TButton *Button2;
        TRichEdit *RichEdit1;
        TLabel *Label6;
        void __fastcall btn_LoginClick(TObject *Sender);
        void __fastcall FormDestroy(TObject *Sender);
        void __fastcall Button1Click(TObject *Sender);
        void __fastcall btn_SerialPortClick(TObject *Sender);
        void __fastcall btn_SPTestClick(TObject *Sender);
        void __fastcall Button2Click(TObject *Sender);
        void __fastcall FormCreate(TObject *Sender);
private:	// User declarations
public:		// User declarations
        __fastcall TMainForm(TComponent* Owner);

private:
        // 网络环境初始化
        bool initSocket();
        // 网络环境清除
        bool finishSocket();

        void initRemoteSocket();

        void login();
        void logoff();

        void __fastcall dealMsg();
        void __fastcall dealSerialPort();

        void addUserList(int sid, String name);
        void delUserList(int sid);
        void delAllUserList();
        String findUserById(int sid);

        // 心跳函数
        void __fastcall onKeeplive(TObject *Sender);

        // 转地址码
        std::string __fastcall convertIntToAddr(String in);

        // 存消息队列
        void saveMeterInfo(int sid, String msg);
        
        size_t meterSize();
        // 取消息队列
        void getMeterInfo(stMeter& in);
private:
        bool m_isConnect;
        SOCKET m_cltSocket;
        sockaddr_in m_serverAddress;
        MyThread* m_thread;
        MyThread* m_thread2;
        std::vector<stUserInfo> m_userList;
        int  m_sid;
        TTimer*  m_timer;
        SerialPort* m_serialport;
        bool m_isSerialPort;

        std::vector<stMeter> m_msg;
        TCriticalSection* lock;
};

class MyThread : public TThread
{
public:
    __fastcall MyThread(bool CreateSuspended)
       : TThread(CreateSuspended)
       , m_callback(NULL)
    {
    
    }


    void setCallBack(func callback)
    {
        m_callback = callback;
    }
protected:

    void __fastcall Execute()
    {
        while (!Terminated)
        {
            if(NULL == m_callback) break;
            m_callback();
            if(Suspended) Suspend(); // 暂停线程执行
        }
    }
private:
    func  m_callback;
};

// 串口类
class SerialPort
{
public:
    SerialPort();
    ~SerialPort();

    void Setting(String com, DWORD &baudRate, BYTE& Parity);

    bool Connect();
    bool Disconnect();

    bool Write(const char* data, DWORD dataSize);
    bool Read(char* buffer, DWORD bufferSize);
private:
    String  m_com;
    DWORD   m_baudRate;
    BYTE    m_parity;

    HANDLE  m_hSerial;
    DCB dcbSerialParams;
    COMMTIMEOUTS timeouts;
};
//---------------------------------------------------------------------------
extern PACKAGE TMainForm *MainForm;
//---------------------------------------------------------------------------
#endif

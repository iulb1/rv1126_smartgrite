//---------------------------------------------------------------------------

#include <vcl.h>
#include <string>
#include <stdio.h>
#include <sstream>
#include <iomanip>
#include <cstdio>
#include <stdlib.h>

#pragma hdrstop

#include "Unit1.h"

#define REPLY 0x80

#define CMD_LOGIN 0x01
#define CMD_LOGOFF 0x02
#define CMD_KEEPLIVE 0x03
#define CMD_METER 0x04
#define CMD_TEXT 0x05

#define TYPE_USER 0x00 //上位机用户
#define TYPE_BOARD 0x01 //下位机设备

#pragma pack(1)
typedef struct {
int flag; // 固定为 0x12344321
int sid; // 源 id 号
int did; // 目标 id 号
char cmd; // CMD_LOGIN, CMD_LOGOFF, CMD_KEEP, CMD_RELAY
} PKTH;

typedef struct {
int id; //初始为 0
char type; //TYPE_USER, TYPE_BOARD
char name[20];
char pwd[20];
char rsv[26]; //保留
} MYINFO;

typedef struct {
 PKTH pkth;
 MYINFO myinfo;
}ST_CMD_COMMU;
#pragma pack()


//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TMainForm *MainForm;
//---------------------------------------------------------------------------
__fastcall TMainForm::TMainForm(TComponent* Owner)
        : TForm(Owner)
        , m_isConnect(false)
        , m_sid(0)
        , m_isSerialPort(false)
{
        m_thread = new MyThread(true);
        m_thread->setCallBack(&dealMsg);

        m_thread2 = new MyThread(true);
        m_thread2->setCallBack(&dealSerialPort);

        m_serialport = new SerialPort();

        // 定时器属性
        m_timer = new TTimer(this);
        m_timer->Interval = 1000; // 1000毫秒 = 1秒 9秒一次心跳
        m_timer->Enabled = false;
        // 绑定定时器事件处理函数
        m_timer->OnTimer = onKeeplive;

        comb_type->Items->Add("上位机用户");
        comb_type->Items->Add("电表设备");

        cb_PARITY->Items->Add("奇效验");
        cb_PARITY->Items->Add("偶效验");
        cb_PARITY->Items->Add("无效验");

        edt_Password->Text = "123456";


        cb_elcAddr->Items->Add("219210017440");
        cb_elcAddr->Items->Add("202308266090");

        ComboBox2->Items->Add("当前正向有功总电能");
        ComboBox2->Items->Add("A相电压");
        re_Content->Clear();

        lock = new TCriticalSection();

        initSocket();
}
//---------------------------------------------------------------------------
char* ConvertToChar(String str)
{
    AnsiString ansiStr(str.c_str());
    char* charStr = new char[ansiStr.Length() + 1];
    memset(charStr, 0,  ansiStr.Length() + 1);
    strcpy(charStr, ansiStr.c_str());
    return charStr;
}

void __fastcall TMainForm::btn_LoginClick(TObject *Sender)
{
   if(m_isConnect == false) {

        initRemoteSocket();
        
        // 启动线程
        if(m_thread) m_thread->Resume();

        // 发送登录消息
        login();

        // 开启心跳
        m_timer->Enabled = true;

        m_isConnect = true;
        
        btn_Login->Caption = "退出";
        return;
   }

   if(m_isConnect == true) {
        m_isConnect = false;

        // 退出消息
        logoff();

        // 暂停心跳
        m_timer->Enabled = false;
        
        //  暂停线程
        if(m_thread) m_thread->Suspend();

        delAllUserList();
        
        btn_Login->Caption = "登录";
   }
}

bool TMainForm::initSocket()
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        ShowMessage("Failed to initialize Winsock");
        return false;
    }

    m_cltSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_cltSocket == INVALID_SOCKET)
    {
        ShowMessage("Failed to create socket");
        WSACleanup();
        return false;
    }

    return true;
}

void TMainForm::login()
{
    ST_CMD_COMMU cmd_info;
    memset(&cmd_info, 0, sizeof(ST_CMD_COMMU));
    cmd_info.pkth.flag = 0x12344321;
    cmd_info.pkth.sid = 0;
    cmd_info.pkth.did = 0;
    cmd_info.pkth.cmd = 0x1;

    cmd_info.myinfo.id = 0;

    // 获取当前下拉菜单中的type
    if(comb_type->Text == "上位机用户"){
        cmd_info.myinfo.type =  TYPE_USER;
    } else {
        cmd_info.myinfo.type = TYPE_BOARD;
    }

    // username
    size_t max_cpy_len = (sizeof(cmd_info.myinfo.name) - 1 > strlen(edt_UserName->Text.c_str()))? strlen(edt_UserName->Text.c_str()): sizeof(cmd_info.myinfo.name) - 1;
    memcpy(&cmd_info.myinfo.name, edt_UserName->Text.c_str(),max_cpy_len);
    /*
    char* cur_name = ConvertToChar(edt_UserName->Text);
    if (strlen(cur_name) > sizeof(cmd_info.myinfo.name) -1) {
       memcpy(&cmd_info.myinfo.name, cur_name, sizeof(cmd_info.myinfo.name) -1);
    }else {
       memcpy(&cmd_info.myinfo.name, cur_name, strlen(cur_name));
    }
    delete[] cur_name;
    */



    //password
    /*
    char* user_passwd = ConvertToChar(edt_Password->Text);
    if (strlen(user_passwd) > sizeof(cmd_info.myinfo.pwd) -1) {
       memcpy(&cmd_info.myinfo.pwd, user_passwd, sizeof(cmd_info.myinfo.pwd) -1);
    }else {
       memcpy(&cmd_info.myinfo.pwd, user_passwd, strlen(user_passwd));
    }
    delete[] user_passwd;
    */

    if(strlen(edt_Password->Text.c_str()) == 0) {
        // set nil password
        memcpy(&cmd_info.myinfo.pwd, "0", strlen("0"));
    } else {
        size_t max_cpy_len = (sizeof(cmd_info.myinfo.pwd) - 1 > strlen(edt_Password->Text.c_str())) ? strlen(edt_Password->Text.c_str()) :  sizeof(cmd_info.myinfo.pwd) - 1;
        memcpy(&cmd_info.myinfo.pwd, edt_Password->Text.c_str(), max_cpy_len);
    }

    //memcpy(&cmd_info.myinfo.pwd, "123456", strlen("123456"));

    int sendResult = sendto(m_cltSocket, (char*)&cmd_info, sizeof(cmd_info), 0, (sockaddr*)&m_serverAddress, sizeof(m_serverAddress));
    if (sendResult == SOCKET_ERROR)
    {
        ShowMessage("Send data failed.");
        return;
    }

}

void TMainForm::logoff()
{
    if(this->m_sid == 0) {
        return;
    }
    ST_CMD_COMMU cmd_info;
    memset(&cmd_info, 0, sizeof(CMD_LOGIN));
    cmd_info.pkth.flag = 0x12344321;
    cmd_info.pkth.sid = this->m_sid;
    cmd_info.pkth.did = 0;
    cmd_info.pkth.cmd = 0x02;

    int sendResult = sendto(m_cltSocket, (char*)&cmd_info, sizeof(cmd_info), 0, (sockaddr*)&m_serverAddress, sizeof(m_serverAddress));
    if (sendResult == SOCKET_ERROR)
    {
        ShowMessage("Send data failed.");
        return;
    }
}

std::string IntToHexString(char value)
{
    std::stringstream ss;
    ss << std::hex << std::setw(2) << std::setfill('0') <<  static_cast<int>(value);

    std::string hexString = ss.str();

      // 截取最后两个字符
    if (hexString.length() >= 2)
    {
        hexString = hexString.substr(hexString.length() - 2);
    }

    return hexString;
}

char hexStringToChar(std::string & in)
{
    int decimal;
    sscanf(in.c_str(), "%02x", &decimal);
    return decimal;
}

int hexCharToInt(char in)
{
    std::string i = IntToHexString(in);
    int ret = atoi(i.c_str());
    return ret;
    //sscanf(sz, "%02x", &decimal);
    //return  decimal;
}

void __fastcall TMainForm::dealMsg()
{
   // 接收数据
    char buffer[1024*64] = {0};
    int recvSize = 0;
    do
    {
        recvSize = recvfrom(m_cltSocket, buffer, sizeof(buffer), 0, NULL, NULL);
        if (recvSize > 0)
        {
            buffer[recvSize] = '\0';
            if(recvSize >= sizeof(ST_CMD_COMMU))
            {
                ST_CMD_COMMU* st = (ST_CMD_COMMU*)&buffer;

                //打印
                String info = "rec: cmd [";
                info +=  IntToStr(st->pkth.cmd);
                info += "]   sid:";
                info += IntToStr(st->pkth.sid);
                info += " did:";
                info += IntToStr(st->pkth.did);

                //re_Content->Text  += info;

                switch(st->pkth.cmd)
                {
                case 0x81:
                    {
                         this->m_sid = st->pkth.did;
                         String name;
                         if(st->pkth.sid == st->pkth.did){
                             name = String(st->myinfo.name) + "(本人)";
                         } else {
                             name = String(st->myinfo.name);
                         }

                         this->addUserList(st->pkth.sid, name);
                 }
                    break;
                case 0x82:
                case 0x2:
                {
                        this->delUserList(st->pkth.sid);
                }
                break;
                case 0x83:
                {}
                break;
                default:
                {
                  ShowMessage(IntToStr(st->pkth.cmd));
                }
                }
            }
            else if(recvSize>= sizeof(PKTH))
            {
              // 其他用户的
               PKTH* st = (PKTH*)&buffer;
               switch(st->cmd)
               {
               case CMD_LOGIN:
               {
                  ShowMessage("Send data failed.");
               }
               break;
               case 0x83: //Keeplive
               {
                   //this->delUserList(st->sid);
               }
               break;
               case 0x82:
               case 0x2:
               case -126:
               {
                 this->delUserList(st->sid);
               }
               break;
               case -125:
               {}
               break;
               case CMD_TEXT:
               {
                  String username = findUserById(st->sid);
                  username += ":";
                  char* pContent = ((char*)&buffer) + sizeof(PKTH);

                  username += pContent;
                  re_Content->Lines->Add(username);
               }
               break;
               case CMD_METER:
                {
                  String username = findUserById(st->sid);
                  std::string temp =  username.c_str();
                  temp += std::string(": CMD_METER :");
                  char* pContent = ((char*)&buffer) + sizeof(PKTH);


                  for(size_t i =0; i < recvSize - sizeof(PKTH); i++){
                       temp +=  IntToHexString(pContent[i]) + " ";
                  }
                  //pContent;
                  re_Content->Lines->Add(temp.c_str());

                  String temp2 = pContent;
                  saveMeterInfo(st->sid, temp2);
                }
                break;
               case 0x84:
               case -124:
               {
                  String username = findUserById(st->sid);
                  std::string temp =  username.c_str();
                  temp += std::string(": CMD_METER :");
                  char* pContent = ((char*)&buffer) + sizeof(PKTH);
                  for(size_t i =0; i < recvSize - sizeof(PKTH); i++){
                       temp +=  IntToHexString(pContent[i]) + " ";
                  }
                  //pContent;
                  re_Content->Lines->Add(temp.c_str());                    // 找特征码

                    char* pCode =  pContent + 14;
                    if( pCode[0] == 0x33 && pCode[1] == 0x33 && pCode[2] == 0x34 && pCode[3] == 0x33){
                       double temp = 0.0f;
                       //std::string strCode( (char)());
                       temp += (double)(hexCharToInt(pCode[4]- 0x33) *0.01 );
                       temp += (double)(hexCharToInt(pCode[5]- 0x33) * 1.0f);
                       temp += (double)(hexCharToInt(pCode[6]- 0x33) * 100.0f);
                       temp += (double)(hexCharToInt(pCode[7]- 0x33) * 10000.0f);
                       //float temp = hexStringToChar(pContent[4]-0x33) * 0.01 + hexStringToChar(std::string(pContent[5]-0x33)) * 100 +  hexStringToChar(std::string(pContent[6]-0x33)) * 10000 +  hexStringToChar(std::string(pContent[7]-0x33)) * 10000;
                       String content = "结果:";
                       std::stringstream ss;
                       ss << std::fixed << std::setprecision(4) << temp;
                       std::string strtem = ss.str();
                       content +=  strtem.c_str();
                       content +=  "kWh";
                       Label6->Caption = content;
                    } else if( pCode[0] == 0x33 && pCode[1] == 0x34 && pCode[2] == 0x34 && pCode[3] == 0x35){
                       double temp = 0.0f;
                       //std::string strCode( (char)());
                       temp += (double)(hexCharToInt(pCode[4]- 0x33) *0.1 );
                       temp += (double)(hexCharToInt(pCode[5]- 0x33) * 10.0f);
                        String content = "结果:";
                       std::stringstream ss;
                       ss << std::fixed << std::setprecision(4) << temp;
                       std::string strtem = ss.str();
                       content +=  strtem.c_str();
                       content +=  "V";
                       Label6->Caption = content;

                    }
               }
               break;
               default:
               {
                   ShowMessage("未知的协议号" +IntToStr(st->cmd));
               }
               break;

               }
            } else {
               ShowMessage(recvSize);
            }
            // 处理消息
        }
    } while (recvSize > 0);
}

void __fastcall TMainForm::dealSerialPort()
{
        char resp[25] = {0};
        bool ret = m_serialport->Read(&resp[0], 25);
        if(ret == true) {
            std::string showMsg = "串口接收:";
            int max_len = 0;
            for( int i =0; i < 25; i++){
                if(resp[i] == 0) {
                 break;
                }
                showMsg += IntToHexString(resp[i]) + " ";
            }
           re_SerialContent->Lines->Add(showMsg.c_str());


           if(meterSize()>0) {
              stMeter st;
              getMeterInfo(st);

              char* sendMsg = new char[sizeof(PKTH) + 25 + 1];
              memset(sendMsg, 0, sizeof(PKTH) + 25 + 1);
             //发送消息给 //todo
             PKTH send;
             send.flag =0x12344321;
             send.sid = m_sid;
             send.did = st.sid;
             send.cmd = 0x84;
             memcpy(sendMsg, &send, sizeof(PKTH));
             memcpy(sendMsg+sizeof(PKTH),  resp, 25);
             int sendResult = sendto(m_cltSocket, sendMsg,  sizeof(PKTH) + 25, 0, (sockaddr*)&m_serverAddress, sizeof(m_serverAddress));
             if (sendResult == SOCKET_ERROR)
             {
                  ShowMessage("[dealSerialPort]Send data failed.");
                return;
             }
           }
        }

}

void TMainForm::addUserList(int sid, String name)
{
    for(size_t i = 0; i < m_userList.size(); i++) {
        if(m_userList[i].sid == sid)
        return;
    }
    stUserInfo userInfo;
    userInfo.sid = sid;
    userInfo.name = name;
    m_userList.push_back(userInfo);

    lst_UserInfo->Items->Add(userInfo.name);
}

void TMainForm::delUserList(int sid)
{
    std::vector<stUserInfo>::iterator itr = m_userList.begin();

    int i = 0;
    for(; itr != m_userList.end(); ++itr) {
        if(itr->sid == sid) {
           m_userList.erase(itr);
           lst_UserInfo->Items->Delete(i);
           break;
        }
        i += 1;
    }
}

void TMainForm::delAllUserList()
{
   m_userList.clear();
   lst_UserInfo->Items->Clear();
}

String TMainForm::findUserById(int sid)
{
    std::vector<stUserInfo>::iterator itr = m_userList.begin();
    for(; itr != m_userList.end(); ++itr) {
        if(itr->sid == sid) {
           return itr->name;
        }
    }
    return "";
}

void __fastcall TMainForm::onKeeplive(TObject *Sender)
{
   if (this->m_sid == 0) return;
   PKTH cmd_info;
   cmd_info.flag = 0x12344321;
   cmd_info.sid = this->m_sid;
   cmd_info.did = 0;
   cmd_info.cmd = CMD_KEEPLIVE;

   int sendResult = sendto(m_cltSocket, (char*)&cmd_info, sizeof(cmd_info), 0, (sockaddr*)&m_serverAddress, sizeof(m_serverAddress));
    if (sendResult == SOCKET_ERROR)
    {
        ShowMessage("Send data failed.");
        return;
    }
}

bool TMainForm::finishSocket()
{
    if(m_timer){
        m_timer->Enabled = false;
        delete m_timer;
        m_timer = NULL;
    }

    if (m_thread != NULL)
    {
        //如果线程未启动
        m_thread->Terminate();
        if (m_thread->Suspended){
            m_thread->Resume();
        }

        m_thread->WaitFor();
        delete m_thread;
        m_thread = NULL;
    }

    if (m_thread2 != NULL)
    {
        m_thread2->Terminate();

        if (m_thread2->Suspended){
            m_thread2->Resume();
        }
        m_thread2->WaitFor();
        delete m_thread2;
        m_thread2 = NULL;
    }

    if(m_serialport){
       delete m_serialport;
       m_serialport = NULL;
    }

    closesocket(m_cltSocket);
    WSACleanup();

    if(lock) delete(lock);
    return true;
}

void TMainForm::initRemoteSocket()
{
    // 服务器port
    int svr_port = StrToInt(edt_SvrPort->Text);

    m_serverAddress.sin_family = AF_INET;
    m_serverAddress.sin_port = htons(svr_port);          // 设置服务器端口

    //获取server ip
    char* svr_ip = ConvertToChar(edt_ip->Text);
    m_serverAddress.sin_addr.s_addr = inet_addr(svr_ip); // 设置服务器IP地址
    delete[] svr_ip;
}
//---------------------------------------------------------------------------


void __fastcall TMainForm::FormDestroy(TObject *Sender)
{
    finishSocket();
}
//---------------------------------------------------------------------------

void __fastcall TMainForm::Button1Click(TObject *Sender)
{
    // 寻找已经选中的客户端
    if(lst_UserInfo->ItemIndex == -1){
       ShowMessage("请选择目标用户");
       return;
    }

    // 获取字符串内容
    if(edt_SendMsg->Text.Length() == 0){
      ShowMessage("请输入发送的内容");
      return;
    }

    PKTH cmd_info;
    cmd_info.flag = 0x12344321;
    cmd_info.sid = this->m_sid;
    cmd_info.cmd = CMD_TEXT;

    for (int i = 0; i < lst_UserInfo->Items->Count; i++)
    {
        if (lst_UserInfo->Selected[i])
        {
            cmd_info.did = m_userList[i].sid;
            break;
        }
    }

    char *msg = ConvertToChar(edt_SendMsg->Text);
    char* p = new char[sizeof(PKTH) + strlen(msg) + 1];
    memset(p, 0, sizeof(PKTH) + strlen(msg) + 1);
    memcpy(p, &cmd_info, sizeof(PKTH));
    memcpy(p+sizeof(PKTH), msg, strlen(msg));

   int sendResult = sendto(m_cltSocket, p, sizeof(PKTH) + strlen(msg) + 1, 0, (sockaddr*)&m_serverAddress, sizeof(m_serverAddress));

   delete[] p;
   delete[] msg;
    if (sendResult == SOCKET_ERROR)
    {
        ShowMessage("Send data failed.");
        return;
    }
}


std::string __fastcall TMainForm::convertIntToAddr(String in)
{
    std::string address = in.c_str();
    std::string formattedAddress;

    for (int i = address.length() - 2; i >= 0; i -= 2) {
        std::string segment = address.substr(i, 2);
        formattedAddress += hexStringToChar(segment);
        //ShowMessage(segment.c_str());
        //int t = StrToInt(segment.c_str());
        //char temp = (char)t;
        //formattedAddress += IntToHexString(temp);
    }

    //for (size_t i = 0; i < address.length(); i += 2) {
    //    std::string segment = address.substr(i, 2);
    //    formattedAddress += segment;
    //}
    return  formattedAddress;
}

void TMainForm::saveMeterInfo(int sid, String msg)
{
    lock->Acquire();  // 获取锁
    try
    {
        stMeter stinfo;
        stinfo.sid = sid;
        stinfo.cmd_meter = msg;
        m_msg.push_back(stinfo);
        m_serialport->Write(msg.c_str(), msg.Length());
    }
    __finally
    {
        lock->Release();  // 释放锁
    }
}

size_t TMainForm::meterSize()
{
    lock->Acquire();  // 获取锁
    try
    {
        return m_msg.size();
    }
    __finally
    {
        lock->Release();  // 释放锁
    }
}

void TMainForm::getMeterInfo(stMeter& in)
{
    lock->Acquire();  // 获取锁
    try
    {
       if(m_msg.empty()) return;
       
       in.sid = m_msg[0].sid;
       in.cmd_meter = m_msg[0].cmd_meter;
       m_msg.erase(m_msg.begin());
    }
    __finally
    {
        lock->Release();  // 释放锁
    }
}

SerialPort::SerialPort()
    :m_hSerial(0)
{

}

SerialPort::~SerialPort()
{
   Disconnect();
}

void SerialPort::Setting(String com, DWORD &baudRate, BYTE& parity)
{
    m_com = com;
    m_baudRate = baudRate;
    m_parity = parity;
}

bool SerialPort::Connect()
{
    DCB dcbSerialParams = { 0 };
    COMMTIMEOUTS timeouts = { 0 };

    // 打开串口
    m_hSerial = CreateFile(m_com.c_str(), GENERIC_READ | GENERIC_WRITE,
                      0,      //  must be opened with exclusive-access
                      NULL,   //  default security attributes
                      OPEN_EXISTING, //  must use OPEN_EXISTING
                      FILE_ATTRIBUTE_NORMAL,      //  not overlapped I/O
                      NULL ); //  hTemplate must be NULL for comm devices

    if (m_hSerial == INVALID_HANDLE_VALUE)
    {
        return false;
    }

    // 配置串口参数
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    if (!GetCommState(m_hSerial, &dcbSerialParams))
    {
        // 处理获取串口参数失败的情况
        Disconnect();
        return false;
    }

    dcbSerialParams.BaudRate = m_baudRate; // 频率
    dcbSerialParams.ByteSize = 8;          // 设置数据位为8
    dcbSerialParams.StopBits = ONESTOPBIT; // 设置停止位为1
    dcbSerialParams.Parity = m_parity;     // 设置校验位为无校验

    if (!SetCommState(m_hSerial, &dcbSerialParams))
    {
        // 处理设置串口参数失败的情况
        Disconnect();
        return false;
    }
    return true;
}

bool SerialPort::Disconnect()
{
    if(0 != m_hSerial) {
      CloseHandle(m_hSerial);
      m_hSerial = 0;
      return true;
   }
   return false;
}

bool SerialPort::Write(const char* data, DWORD dataSize)
{
    DWORD bytesWritten;
    if (!WriteFile(m_hSerial, data, dataSize, &bytesWritten, NULL))
    {
         return false;
    }
    return true;
}

bool SerialPort::Read(char* buffer, DWORD bufferSize)
{
    COMMTIMEOUTS timeouts;
    timeouts.ReadIntervalTimeout = 0;
    timeouts.ReadTotalTimeoutMultiplier = 0;
    timeouts.ReadTotalTimeoutConstant = 10; // 设置为10毫秒
    timeouts.WriteTotalTimeoutMultiplier = 0;
    timeouts.WriteTotalTimeoutConstant = 0;

    if (SetCommTimeouts(m_hSerial, &timeouts))
    {
        DWORD bytesRead;
        if (!ReadFile(m_hSerial, buffer, bufferSize, &bytesRead, NULL))
        {
                return false;
        // 处理读取串口失败的情况
        //throw std::runtime_error("串口读取失败！");
        }
        if (bytesRead == 0 ) return false;
    }

    return true;
}
    
//---------------------------------------------------------------------------


void __fastcall TMainForm::btn_SerialPortClick(TObject *Sender)
{

    if(m_isSerialPort == false) {

        BYTE parity = 0;
        if(cb_PARITY->Text == "无校验"){
         parity =  NOPARITY;
        } else if(cb_PARITY->Text == "偶校验") {
         parity =  EVENPARITY;
        } else if (cb_PARITY->Text == "奇校验") {
          parity = ODDPARITY;
        }
         m_serialport->Setting(edt_Com->Text, StrToInt(edt_boundrate->Text), parity);

        bool ret = m_serialport->Connect();
        if( ret == false){
            re_SerialContent->Lines->Add("COM打开失败");
        } else {
            re_SerialContent->Lines->Add("COM打开成功");
            m_isSerialPort = true;
            btn_SerialPort->Caption = "关闭串口";

            // 线程2启动
            if(m_thread2) m_thread2->Resume();
        }

    } else {
         bool ret = m_serialport->Disconnect();
         if(ret == false){
            re_SerialContent->Lines->Add("COM关闭失败");
         } else {
            re_SerialContent->Lines->Add("COM关闭成功");

            //  暂停线程
            if(m_thread2) m_thread2->Suspend();
         }
         m_isSerialPort = false;
         btn_SerialPort->Caption = "打开串口";
    }
}
//---------------------------------------------------------------------------

void SplitString(const String& inputString, char delimiter, TStrings* outputStrings)
{
    outputStrings->Clear();
    outputStrings->Delimiter = delimiter;
    outputStrings->DelimitedText = inputString;
}

void __fastcall TMainForm::btn_SPTestClick(TObject *Sender)
{
   String temp = edt_testCode->Text;

   //show mesg
   re_SerialContent->Lines->Add("串口发送:" + temp);

   TStringList* outputList = new TStringList;
   SplitString(temp, ' ', outputList);

   char szCode[17] = {0};
   for (int i = 0; i < outputList->Count; i++)
    {
        String str = "0x" + outputList->Strings[i];
        int iCode = StrToInt(str);
        szCode[i] = iCode;
    }

   delete outputList;

   bool ret = m_serialport->Write(&szCode[0], 16);
   if(ret == false){
       re_SerialContent->Lines->Add("串口写入失败");
       return;
   }
}


//---------------------------------------------------------------------------




void __fastcall TMainForm::Button2Click(TObject *Sender)
{
    // 寻找已经选中的客户端
    if(lst_UserInfo->ItemIndex == -1){
       ShowMessage("请选择目标用户");
       return;
    }

    // 获取抄表用户的id
    int did = 0;
    for (int i = 0; i < lst_UserInfo->Items->Count; i++)
    {
        if (lst_UserInfo->Selected[i])
        {
            did = m_userList[i].sid;
            break;
        }
    }

    // 获取抄表地址
    String addr = cb_elcAddr->Text;

    std::string strAddr = convertIntToAddr(addr);

    // 发报长度为16
    char szSendMsg[16] = {0};
    szSendMsg[0]=0x68;
    szSendMsg[7]=0x68;
    szSendMsg[8]= 0x11; //功能吗
    szSendMsg[9] =0x04;// 后面数据的长度
    //构造地址
    size_t cpy_len = (strAddr.length() >6)?6:strAddr.length(); 
    memcpy((char*)(&szSendMsg[1]),  strAddr.c_str(), cpy_len);

    //数据标示需要区分 这里写死,相当于查表
    String func = ComboBox2->Text;

    if (func == "当前正向有功总电能"){
        szSendMsg[10] =0x33;
        szSendMsg[11] =0x33;
        szSendMsg[12] =0x34;
        szSendMsg[13] =0x33;
    } else if(func == "A相电压") {
        szSendMsg[10] =0x33;
        szSendMsg[11] =0x34;
        szSendMsg[12] =0x34;
        szSendMsg[13] =0x35;
    }
    
     // 计算校验值
     char sum = 0;
     for (int i = 0; i< 14; i++){
         sum += szSendMsg[i];
     }
     szSendMsg[14] = sum;

     // 结束
     szSendMsg[15] =0x16;

     //查询功能

     char send[sizeof(PKTH) + 16] = {0};

     PKTH cmd_info;
     cmd_info.flag = 0x12344321;
     cmd_info.sid = this->m_sid;
     cmd_info.did = did;
     cmd_info.cmd = CMD_METER;

     memcpy(send, &cmd_info, sizeof(cmd_info));
     memcpy(send+sizeof(PKTH), szSendMsg, 16);
      int sendResult = sendto(m_cltSocket, (char*)&send, sizeof(PKTH) + 16, 0, (sockaddr*)&m_serverAddress, sizeof(m_serverAddress));
    if (sendResult == SOCKET_ERROR)
    {
        ShowMessage("Send data failed.");
        return;
    }
}
//---------------------------------------------------------------------------




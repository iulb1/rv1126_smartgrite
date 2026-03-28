--- START OF FILE UDPSClient.txt ---

Project1
--------------------------------------------------
// UDP 客户端项目文件

//---------------------------------------------------------------------------

#include <vcl.h> // VCL 库头文件，包含 Borland C++ Builder 组件
#pragma hdrstop // 预编译头文件结束

//---------------------------------------------------------------------------
USEFORM("Unit1.cpp", Form1); // 使用 Unit1.cpp 中定义的 Form1 表单
//---------------------------------------------------------------------------
WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) // 程序入口点
{
    try // 异常处理
    {
        Application->Initialize(); // 初始化应用程序
        Application->CreateForm(__classid(TForm1), &Form1); // 创建 Form1 表单
        Application->Run(); // 运行应用程序
    }
    catch (Exception &exception) // 捕获异常
    {
        Application->ShowException(&exception); // 显示异常信息
    }
    catch (...) // 捕获所有异常
    {
        try // 再次尝试抛出异常
        {
            throw Exception(""); // 抛出一个空异常
        }
        catch (Exception &exception) // 捕获异常
        {
            Application->ShowException(&exception); // 显示异常信息
        }
    }
    return 0; // 程序正常退出
}
//---------------------------------------------------------------------------


Unit1
--------------------------------------------------
// Form1 对应的单元文件

//---------------------------------------------------------------------------

#include <vcl.h> // VCL 库头文件
#pragma hdrstop // 预编译头文件结束
#include "stdint.h" // 标准整数类型头文件
#include "Unit1.h" // Form1 的头文件
#include <winbase.h> // Windows API 头文件

//---------------------------------------------------------------------------
#pragma package(smart_init) // 智能初始化
#pragma resource "*.dfm" // 链接表单资源文件
TForm1 *Form1; // Form1 表单的全局指针
//---------------------------------------------------------------------------


#include "winsock.h" // Windows Socket API 头文件
#include "stdio.h"  // 标准输入输出头文件


#define FLAG  0x12344321 // 数据包标志
#define REPLY 0x80       // 回复标志

/// 命令定义
#define CMD_LOGIN  0x01 // 登录命令
#define CMD_LOGOFF 0x02 // 注销命令
#define CMD_KEEP   0x03 // 保活命令
#define CMD_METER  0x04 // 抄表命令
#define CMD_TEXT   0x05 // 文本消息命令
#define CMD_ICM    0x06 // ICM 数据命令
//
//
//
#define TYPE_USER    0x00 // 用户类型
#define TYPE_DEVICE  0x01 // 设备类型
//

////////////////////////////////
#pragma pack(1) // 设置结构体字节对齐为 1 字节

typedef struct { // 数据包头结构体
    unsigned int  flag;  // 数据包标志
    unsigned int  sid;   // 源 ID
    unsigned int  did;   // 目标 ID
    unsigned char cmd;   // 命令
} PKTH;

//.....自定义数据部分....

typedef struct { // 用户/设备信息结构体
    unsigned int  id;     // ID，初始为 0
    unsigned char type; // 类型：用户或设备
    unsigned char name[20]; // 用户名/设备名
    unsigned char pwd[20];  // 密码
    char rsv[26];        // 保留字段
} MYINFO;

/////抄表/////////  for DLT645 //////////////
typedef struct { // DLT645 协议头结构体
    unsigned char F0;      // 0x68
    unsigned char A[6];  // 地址域
    unsigned char F1;      // 0x68
    unsigned char C;      // 控制码
    unsigned char L;      // 数据域长度
} DLT645_HEAD;

//.....数据域.....

typedef struct { // DLT645 协议尾结构体
    unsigned char CS;      // 校验码
    unsigned char F2;      // 0x16
} DLT645_TAIL;
////////////////////////////////////////////

typedef struct{ // ICM 数据结构体
    float accel_x_act; // x 轴加速度
    float accel_y_act; // y 轴加速度
    float accel_z_act; // z 轴加速度
    float gyro_x_act;  // x 轴角速度
    float gyro_y_act;  // y 轴角速度
    float gyro_z_act;  // z 轴角速度
    float temp_act;   // 温度
} ICM_ACT ;

#pragma pack() // 恢复默认字节对齐

////////////////////////////////
int  MY_PORT     = 3000;    // 本地端口
int  SERVER_PORT = 1969;   // 服务器端口
char SERVER_IP[64];        // 服务器 IP 地址

unsigned int T0 = 0;      // 保活计时器
HANDLE  g_hThread=NULL;    // 线程句柄
SOCKET  g_sock=INVALID_SOCKET; // 套接字
MYINFO  g_myinfo ;         // 本机用户信息

///////
#define ICM_BUFSIZE 300      // ICM 数据缓冲区大小
ICM_ACT gICM_acts[ICM_BUFSIZE]; // ICM 数据缓冲区
int     gICM_pos = 0;            // ICM 数据缓冲区当前位置
//
HANDLE hCom = INVALID_HANDLE_VALUE ; // 串口句柄，用于 DLT645
///


bool appclosing = false; // 程序是否正在关闭

void ShowMsg(char *txt){ // 显示消息到 mmMsg 控件
    if( !appclosing )
      Form1->mmMsg->Lines->Add(txt);
}

void ShowDltMsg(char *txt){ // 显示抄表消息到 mmMeter 控件
    if( !appclosing )
      Form1->mmMeter->Lines->Add(txt);
}

// 初始化 Winsock
int StartSock( void )
{
    WSADATA wsaData;
    if( WSAStartup( MAKEWORD( 1,1 ), &wsaData )!=0){ // 初始化 Winsock 1.1 版本
        ShowMsg("\nWSAStartup failed!");
        return -1;
    }
    ShowMsg("\nStartSock OK!");
    return 1;
}

// 创建套接字
int CreateSocket(bool isTCP=true)
{
    SOCKET sock = socket(AF_INET, isTCP?SOCK_STREAM:SOCK_DGRAM,0); // 创建 TCP 或 UDP 套接字
    if(sock==INVALID_SOCKET){
        ShowMsg("\nCreate sock failed!");
        return -1;
    }
    ShowMsg("\nCreate sock OK!");
    return sock;
}

// 绑定套接字到指定端口
int BindSocket( SOCKET s, int port )
{
    int res;
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;         // IPv4 地址族
    addr.sin_port = htons(port);        // 端口号，转换为网络字节序
    addr.sin_addr.s_addr = htonl(INADDR_ANY); // 任意本地 IP 地址
    res = bind(s,(SOCKADDR *)&addr,sizeof(addr)); // 绑定套接字
    if(res==SOCKET_ERROR) { // 绑定失败
        ShowMsg("\nbind failed!");
        return -1;
    }
    ShowMsg("\nBindSocket OK!");
    return 1;
}

// 发送数据到指定 IP 和端口
int SendTo(SOCKET s, char *buf,int len, char *strIP, int port )
{
    struct sockaddr_in addr;
    int res;
    addr.sin_family = AF_INET;            // IPv4 地址族
    addr.sin_port = htons(port);           // 端口号，转换为网络字节序
    addr.sin_addr.s_addr = inet_addr(strIP); // IP 地址，转换为网络字节序
    res = sendto(s,buf,len,0, (SOCKADDR *)&addr,sizeof(addr)); // 发送数据
    if(res<len) { // 发送失败
        ShowMsg("\nsendto failed!");
        return -1;
    }
    return res;
}

// 从套接字接收数据
int RecvFrom(SOCKET s, char *buf,int len, char *strIP, int *port)
{
    int res,addrlen;
    struct sockaddr_in addr;
    addrlen = sizeof(SOCKADDR);
    res = recvfrom(s,buf,len, 0, (SOCKADDR*)&addr,&addrlen); // 接收数据
    if(res<=0) { // 接收失败
        //ShowMsg("\nRecvFrom failed code=%d !",WSAGetLastError());
        return -1;
    }
    *port = ntohs(addr.sin_port);           // 端口号，转换为主机字节序
    strcpy(strIP,inet_ntoa(addr.sin_addr));  // IP 地址，转换为字符串
    return res;
}


// 检查套接字是否有数据可读
int need2recv(int sock)
{
  int res = 0 ;
  struct timeval to;
  fd_set rs;
  FD_ZERO(&rs);             // 清空文件描述符集
  FD_SET(sock,&rs);         // 将套接字添加到文件描述符集
  to.tv_sec  = 0;          // 设置超时时间为 0 秒
  to.tv_usec = 0;          // 设置超时时间为 0 微秒
  select(0,&rs,NULL,NULL,&to); // 使用 select 函数检查套接字可读性
  if(FD_ISSET(sock,&rs))   // 如果套接字可读
     res=1;
  return res;
}



// 发送命令
void SendCmd(int sock, char cmd, int sid, int did, char *dat, int datlen, char *ip, int port )
{
    char buf[100000];
    PKTH *pH = (PKTH*)buf;              // 数据包头指针
    char *pdat = (char *)(buf+sizeof(PKTH)) ; // 数据部分指针
    pH->flag= FLAG;                    // 设置数据包标志
    pH->cmd = cmd;                      // 设置命令
    pH->sid = sid;                     // 设置源 ID
    pH->did = did;                     // 设置目标 ID
    if(datlen>0){                        // 如果有数据
        memcpy((char*)pdat, (char*)dat, datlen); // 拷贝数据到数据部分
    }
    SendTo(sock, buf, sizeof(PKTH)+datlen,ip, port ) ; // 发送数据
    T0 = GetTickCount();                // 更新保活计时器
}


////////////////////////////////////////

__fastcall TForm1::TForm1(TComponent* Owner) // Form1 构造函数
        : TForm(Owner)
{
   m_canvas = NULL  ;                // 初始化画布指针
}

// 处理接收到的数据包
void TForm1::ProcessPkt( int sock, char *buf, int pktlen, char *ip, int port )
{
    PKTH *pH ;
    int i,j,res;
    char t[1000];

    if(!buf) // 数据包为空
       return;

    pH = (PKTH*)buf; // 数据包头指针
    if(pH->flag!=FLAG) // 数据包标志不匹配
       return;

    // 根据命令类型进行处理
    if((pH->cmd&0x7F)==CMD_LOGIN) // 登录命令
    {
        MYINFO *ptinfo;
        MYINFO *pinfo = (MYINFO*) (((char*)pH)+sizeof( PKTH )); // 用户信息指针
        int cnt = clbUsers->Count;

        sprintf(t,"CMD_LOGIN sid=%d, did=%d. ", pH->sid,pH->did) ;
        ShowMsg(t);


        for(i=0;i<cnt;i++){ // 查找用户列表中是否存在该用户
            ptinfo = (MYINFO*)(clbUsers->Items->Objects[i]);
            if(ptinfo){
                if(ptinfo->id== pinfo->id)
                    break;
            }
        }

        if(i==cnt){ // 如果用户不存在，则添加到用户列表
            ptinfo = new  MYINFO;
            memcpy((char*)ptinfo,(char*)pinfo,sizeof(MYINFO));

            if(pH->did == ptinfo->id ){   // 如果是登录回应，则将用户信息拷贝到全局变量
                memcpy(&g_myinfo,ptinfo,sizeof(MYINFO));
                sprintf(t,"%s(本人) %s",(char*)ptinfo->name,ptinfo->type==0?"":"(设备)");
            }
            else
                sprintf(t,"%s %s",(char*)ptinfo->name,ptinfo->type==0?"":"(设备)");

            j = clbUsers->Items->Add(t);
            clbUsers->Items->Objects[j] =(TObject*)ptinfo;
        }
        tmrKeepLive->Enabled=true ; // 启用保活计时器
    }
    else if((pH->cmd&0x7F)==CMD_LOGOFF) // 注销命令
    {
        sprintf(t,"CMD_LOGOFF sid=%d, did=%d. ", pH->sid,pH->did) ;
        ShowMsg(t);
        MYINFO *ptinfo;
        int cnt = clbUsers->Count;

        // 从用户列表中移除该用户
        for(i=0;i<cnt;i++)
        {
            ptinfo = (MYINFO*)(clbUsers->Items->Objects[i]);
            if(ptinfo->id==pH->sid) {
                delete ptinfo ;
                clbUsers->Items->Objects[i] = NULL;
                clbUsers->Items->Delete(i);
                break;
            }
        }
    }
    else if((pH->cmd&0x7F)==CMD_KEEP) // 保活命令
    {
        // 不做处理，或可用于更新保活计时器
    }
    else if((pH->cmd&0x7F)==CMD_TEXT) // 文本消息命令
    {
        char *pdat = buf+sizeof( PKTH ); // 文本消息指针
        mmMsg->Lines->Add(pdat);          // 显示文本消息
    }
    else if((pH->cmd&0x7F)==CMD_ICM) // ICM 数据命令
    {
        ICM_ACT *pact = (ICM_ACT*)(buf+sizeof( PKTH )); // ICM 数据指针
        gICM_acts[gICM_pos] = *pact ;                // 存储 ICM 数据到缓冲区
        gICM_pos = (gICM_pos+1)% ICM_BUFSIZE ;       // 更新缓冲区位置

        sprintf(t,"CMD_ICM: ax=%.3f,ay=%.3f,az=%.3f , gx=%.3f,gy=%.3f,gy=%.3f , t=%.3f",
            pact->accel_x_act, pact->accel_y_act, pact->accel_z_act,
            pact->gyro_x_act, pact->gyro_y_act, pact->gyro_z_act,
            pact->temp_act );

        lbICMMsg->Caption  = t  ; // 显示 ICM 数据
    }
    else if((pH->cmd&0x7F)==CMD_METER) // 抄表命令
    {
        char isReply = pH->cmd&0x80 ; // 是否为回复
        unsigned char *pdat = buf+sizeof( PKTH ); // 抄表数据指针
        DWORD i, pos = 0,datlen = pktlen-sizeof( PKTH );

        sprintf(t,"CMD_METER(%s):",isReply?"Reply":"Foward");
        ShowDltMsg(t);

        for(i=0;i<datlen;i++){ // 显示抄表数据
            pos+=sprintf(t+pos,"%02X ",pdat[i]);
        }
        ShowDltMsg(t);


        if(pH->cmd&0x80) // 回复
        {
            //DLT645 协议
            if(  *pdat== 0xFE || *pdat == 0x68 ) // DLT645 协议
            {
                DLT645_HEAD   *pH645;
                unsigned char *pD645;


                while( *pdat == 0xFE ) // 跳过 FE 字节
                   pdat++;

                pH645 = (DLT645_HEAD*)pdat ; // DLT645 协议头指针
                pD645 = pdat+sizeof(DLT645_HEAD); // DLT645 数据指针

                //解析645数据///////////////
                for(i=0;i<pH645->L;i++)  // 数据解密
                   pD645[i]=pD645[i]-0x33;

                if(ck2007->Checked) //2007
                {
                   unsigned int DI = *((unsigned int*)pD645); // 数据标识符
                   pD645+=4;//skip DI


                   if( DI == (unsigned int)0x00010000 ){  // 电能量
                       sprintf(t, "结果 = %02X%02X%02X.%02X kWh   ", pD645[3],pD645[2],pD645[1],pD645[0] );
                       ShowDltMsg(t);lbMeterRes->Caption = t;
                   }
                   else if( DI == (unsigned int )0x02010100 ){  // A 相电压
                       sprintf(t, "A相电压 = %X%01X.%01X V   ", pD645[1], pD645[0]>>4,pD645[0]&0x0F);
                       ShowDltMsg(t);lbMeterRes->Caption = t;
                   }
                   else {
                       strcpy(t,"收到回应,未做解析...        ");
                       ShowDltMsg(t);lbMeterRes->Caption= t;
                   }
                }
                else //1997
                {
                   unsigned short DI = *((unsigned short*)pD645);  // 数据标识符
                   pD645+=2;//skip DI

                   if( DI == (unsigned short)0x9010 ){  // 总电能
                       sprintf(t, "总电能 = %02X%02X%02X.%02X kWh   ", pD645[3],pD645[2],pD645[1],pD645[0] );
                       ShowDltMsg(t);lbMeterRes->Caption = t;
                   }
                   else if( DI == (unsigned short)0xB611 ){ // A 相电压
                       sprintf(t, "A相电压 = %X%02X V    ", pD645[1],pD645[0] );
                       ShowDltMsg(t);lbMeterRes->Caption = t;
                   }
                   else {
                       strcpy(t,"收到回应,未做解析...        ");
                       ShowDltMsg(t);lbMeterRes->Caption = t;
                   }
                }
            }
            // Modbus-RTU
            else // Modbus-RTU 协议
            {
                //读 某相 电压
                if( pdat[1]==0x01 || pdat[1]==0x04) // 读寄存器
                {  //   01 04 02 08 FA 3E B3
                   float v;
                   char buf[2];
                   buf[0] = pdat[4];
                   buf[1] = pdat[3];
                   v = *((short*)buf)*0.1;
                   sprintf(t,"电压=%.1fV",v);
                   ShowDltMsg(t);lbMeterRes->Caption = t;
                }
            }
        }
        else //转发 (转发抄表命令到串口)
        {
             char rbuf[300];
             //串口通信
             if( hCom != INVALID_HANDLE_VALUE){ // 检查串口是否打开
                 bool comstate0 = tmrReadCom->Enabled;
                 tmrReadCom->Enabled = false;      // 停止读取串口数据
                 WriteFile(hCom, (char*)pdat, datlen, &datlen, NULL); // 将抄表数据写入串口
                 Sleep(400);                     // 等待串口回应
                 res = ReadFile(hCom, rbuf, sizeof(rbuf), &datlen, NULL); // 从串口读取数据
                 tmrReadCom->Enabled = comstate0;    // 恢复读取串口数据
                 sprintf(t,"Read Com,len=%d ",datlen);
                 ShowDltMsg(t);

                 if(datlen>0){                    // 如果读取到数据
                      SendCmd(g_sock,CMD_METER|REPLY, pH->did, pH->sid,  // 发送回复，源 ID 和目标 ID 对调
                                    rbuf, datlen, SERVER_IP, SERVER_PORT );
                 }
                 else
                      ShowDltMsg("收到电表操作请求，但本地串口未回应，可能未接电表或请求帧错误!");
             }
             else
                 ShowDltMsg("收到电表操作请求，但是我的串口未打开!");
        }
    }

}

// 显示设置面板
void __fastcall TForm1::Button1Click(TObject *Sender)
{
    pnSetup->Align = alClient ;
    pnSetup->Visible = true;
}

// 隐藏设置面板
void __fastcall TForm1::Button2Click(TObject *Sender)
{
    pnSetup->Visible = false;
}


// 登录/注销
void __fastcall TForm1::btLoginClick(TObject *Sender)
{
    int i;
    MYINFO *pmyinfo;

    if(g_sock==INVALID_SOCKET) // 如果未登录
    {
        SERVER_PORT = edServerPort->Text.ToInt();   // 获取服务器端口
        MY_PORT     = edLocalPort->Text.ToInt();    // 获取本地端口
        strcpy(SERVER_IP, edServerIP->Text.c_str()); // 获取服务器 IP

        g_sock = CreateSocket(false);          // 创建 UDP 套接字
        if(g_sock==INVALID_SOCKET)
            return;

        if(BindSocket(g_sock,MY_PORT)<0) {   // 绑定套接字
            closesocket(g_sock);
            g_sock=INVALID_SOCKET;
            MessageBox(NULL,"绑定套接字失败!",NULL,0);
            return;
        }

        strcpy(g_myinfo.name,edUserName->Text.c_str());   // 获取用户名
        strcpy(g_myinfo.pwd, edUserPwd->Text.c_str());    // 获取密码
        g_myinfo.type = cbDeviceType->ItemIndex ;           // 获取设备类型
        SendCmd(g_sock,CMD_LOGIN, 0,0,(char*)&g_myinfo,sizeof(MYINFO), SERVER_IP, SERVER_PORT  ) ; // 发送登录命令

        btLogin->Caption ="退出";                    // 更新按钮文本
        tmrReciever->Enabled = true ;                 // 启用接收计时器
    }
    else  // 如果已登录
    {
        SendCmd(g_sock,CMD_LOGOFF, g_myinfo.id, 0 ,NULL,0,SERVER_IP, SERVER_PORT  ); // 发送注销命令
        tmrKeepLive->Enabled=false;                // 禁用保活计时器
        tmrReciever->Enabled=false;                // 禁用接收计时器
        Sleep(100);
        closesocket(g_sock);                       // 关闭套接字
        g_sock = INVALID_SOCKET ;

        // 清空用户列表
        for(i=0;i<clbUsers->Count;i++) {
            pmyinfo = (MYINFO*)(clbUsers->Items->Objects[i]);
            clbUsers->Items->Objects[i] = NULL;
            delete pmyinfo;
        }
        clbUsers->Clear();

        btLogin->Caption ="登录";          // 更新按钮文本
    }

}


// 窗体创建事件
void __fastcall TForm1::FormCreate(TObject *Sender)
{
    StartSock( );                                       // 初始化 Winsock
    init645Interface(ck2007->Checked?2007:1997);     // 初始化 DLT645 接口

    srand(time(NULL));                               // 初始化随机数生成器
    MY_PORT = rand()%64000+1000;                   // 生成随机本地端口
    edLocalPort->Text = MY_PORT ;                    // 显示本地端口
}


void __fastcall TForm1::FormClose(TObject *Sender, TCloseAction &Action) // 窗体关闭事件
{
   appclosing=true ;                                     // 设置程序正在关闭标志
   ShowMsg("\n程序结束!\n\n");

   if(g_sock!=INVALID_SOCKET)                          // 如果已登录
       btLoginClick(NULL);                            // 注销

   WSACleanup( );                                       // 清理 Winsock
}


void __fastcall TForm1::FormDestroy(TObject *Sender) // 窗体销毁事件
{
   if(m_canvas)                                        // 如果画布已创建
      ReleaseMemCanvas();                            // 释放画布资源
}


void __fastcall TForm1::tmrKeepLiveTimer(TObject *Sender) // 保活计时器事件
{
    if( g_myinfo.id )                              // 如果已登录
        SendCmd(g_sock,CMD_KEEP, g_myinfo.id,0, 0,0, SERVER_IP, SERVER_PORT ); // 发送保活命令
}


void __fastcall TForm1::tmrRecieverTimer(TObject *Sender) // 接收计时器事件
{
    char strIP[20],buf[100000];
    int  port,len;

    if(need2recv(g_sock))                 // 如果有数据可读
    {
        len = RecvFrom(g_sock,(char*)buf,100000,strIP,&port); // 接收数据
        if(len>0)
            ProcessPkt( g_sock, buf, len, strIP, port ) ;  // 处理数据包
    }
    else {
        Sleep(1);                      // 等待 1 毫秒
    }
}


// 发送文本消息
void __fastcall TForm1::btTextSendClick(TObject *Sender)
{
    MYINFO *ptinfo;
    int index = clbUsers->ItemIndex ;         // 获取目标用户索引
    if(index<0){                            // 如果未选择目标用户
        ShowMsg("请选择目标用户!");
        MessageBox(0,"请选择目标用户!",0,0);
        return ;
    }

    ptinfo = (MYINFO*)(clbUsers->Items->Objects[index]); // 获取目标用户信息
    SendCmd(g_sock,CMD_TEXT, g_myinfo.id,ptinfo->id,   // 发送文本消息命令
            edMsg->Text.c_str(),edMsg->Text.Length()+1, SERVER_IP, SERVER_PORT );
}


void __fastcall TForm1::FormResize(TObject *Sender) // 窗体大小改变事件
{
   edMsg->Width =  Panel5->Width - Panel6->Width-40;
   edComSendBox->Width = Panel10->Width - 112;
   if(m_canvas)                                    // 如果画布已创建
      ReleaseMemCanvas();                          // 释放画布资源

   CreateMemCanvas(PaintBoxICM->Width, PaintBoxICM->Height) ; // 创建画布
}



// 字符串转十六进制
int Str2Hex(char *str, char *buf, int bufsize)
{
    int v, i= 0;
    char *p = strtok (str," ");            // 使用空格分割字符串
    if(!buf || !bufsize)
       return 0;
    while(p!=NULL) {
        sscanf(p,"%x",&v);                // 将字符串转换为十六进制数
        if(i<bufsize){
           buf[i] = v; i++;
        }
        else
           break;

        p = strtok(NULL," ");            // 获取下一个字符串
    }
    return i;
}



// 打开/关闭串口
void __fastcall TForm1::btOpenComClick(TObject *Sender)
{
    COMMTIMEOUTS TimeOuts;
    AnsiString comname = "\\\\.\\";       // 支持 COM10 以上的串口
    BYTE  parity[3]={ NOPARITY, EVENPARITY, ODDPARITY};

    comname = comname + edComPort->Text ; // 获取串口名

    if( hCom == INVALID_HANDLE_VALUE){  // 如果串口未打开
        hCom = CreateFile( comname.c_str(), // 打开串口
            GENERIC_READ|GENERIC_WRITE,    // 读写权限
            0,                             // 不共享
            NULL,                          // 默认安全属性
            OPEN_EXISTING,                  // 打开已存在的串口
            FILE_ATTRIBUTE_NORMAL,         // 同步 I/O
            NULL);

        if (hCom == INVALID_HANDLE_VALUE) { // 打开串口失败
            mmComTest->Lines->Add("打开COM失败!\n");
            return ;
        }

        mmComTest->Lines->Add("COM打开成功！\n");
        SetupComm(hCom, 1024, 1024);        // 设置输入输出缓冲区大小

        TimeOuts.ReadIntervalTimeout = MAXDWORD;           // 设置读超时
        TimeOuts.ReadTotalTimeoutMultiplier = 0;
        TimeOuts.ReadTotalTimeoutConstant = 0;

        TimeOuts.WriteTotalTimeoutMultiplier = 1;          // 设置写超时
        TimeOuts.WriteTotalTimeoutConstant = 1;
        SetCommTimeouts(hCom, &TimeOuts);

        DCB dcb;
        GetCommState(hCom, &dcb);                    // 获取串口状态
        dcb.BaudRate = edComRate->Text.ToInt();    // 设置波特率
        dcb.ByteSize = 8;                         // 设置数据位
        dcb.Parity = parity[cbParity->ItemIndex ];  // 设置校验位
        dcb.StopBits = ONESTOPBIT;                  // 设置停止位
        SetCommState(hCom, &dcb);                    // 应用串口设置

        btOpenCom->Caption = "关闭串口";              // 更新按钮文本
        tmrReadCom->Enabled = true;                 // 启用串口读取计时器
    }
    else{                                          // 如果串口已打开
        tmrReadCom->Enabled = false;                // 禁用串口读取计时器
        CloseHandle(hCom);                         // 关闭串口
        hCom  = INVALID_HANDLE_VALUE ;
        btOpenCom->Caption = "打开串口";              // 更新按钮文本
        mmComTest->Lines->Add("COM关闭！\n");
    }
}


// 串口读取计时器事件
void __fastcall TForm1::tmrReadComTimer(TObject *Sender)
{
    bool res;
    char rbuf[1000],showbuf[1000];
    unsigned long len;
    if(hCom  == INVALID_HANDLE_VALUE)            // 如果串口未打开
        return;

    memset(rbuf,0,1000);                        // 清空缓冲区
    res = ReadFile(hCom, rbuf, sizeof(rbuf), &len, NULL); // 读取串口数据
    if(!res) {                                    // 读取失败
        mmComTest->Lines->Add("读串口失败!");
        return ;
    }

    if(len>0){                                    // 如果读取到数据
        int pos = 0, i ;
        mmComTest->Lines->Add("串口接收：");
        if(cbHexShow->Checked){                   // 如果以十六进制显示
            for(i=0;i<len;i++)
                pos+=sprintf(showbuf+pos,"%02X ",(unsigned char)(rbuf[i]));
            mmComTest->Lines->Add(showbuf );
        }
        else                                     // 如果以字符串显示
            mmComTest->Lines->Add(rbuf);
    }
}



void __fastcall TForm1::btComSendClick(TObject *Sender) // 发送串口数据
{
    bool res;
    char buf[1000],showbuf[1000];
    unsigned long len,slen ;
    if(hCom  == INVALID_HANDLE_VALUE)             // 如果串口未打开
        return;


    strcpy(buf, edComSendBox->Text.c_str());      // 获取要发送的数据
    len =  strlen(buf) ;
    mmComTest->Lines->Add("串口发送:");

    if(cbHexSend->Checked){                        // 如果以十六进制发送
       int pos = 0, i ;
       len = Str2Hex(buf,buf,1000);             // 将字符串转换为十六进制
       for(i=0;i<len;i++)
           pos+=sprintf(showbuf+pos,"%02X ",(unsigned char)(buf[i]));
       mmComTest->Lines->Add(showbuf );
    }
    else                                         // 如果以字符串发送
        mmComTest->Lines->Add(buf);

    res = WriteFile(hCom, buf,len, &slen, NULL); // 发送数据
    if(!res || len!=slen) {                       // 发送失败
        mmComTest->Lines->Add("发送失败");
    }

}


// 显示校验和菜单
void __fastcall TForm1::edComSendBoxMouseDown(TObject *Sender,
      TMouseButton Button, TShiftState Shift, int X, int Y)
{
    TPoint p = TPoint(X,Y);

    if(edComSendBox->SelText.Length()==0)      // 如果没有选中任何文本
       return ;

    p = edComSendBox->ClientToScreen(p);
    if(Button==mbRight  && Shift.Contains(ssCtrl)) // 如果按下 Ctrl+右键
        pmMenuCS->Popup(p.x,p.y);     // 弹出校验和菜单
}


// 计算校验和
void __fastcall TForm1::CS1Click(TObject *Sender)
{
    unsigned char buf[1000],CS=0;
    int len,i;

    len = Str2Hex(edComSendBox->SelText.c_str(),buf,1000); // 将选中的文本转换为十六进制
    for(i=0;i<len;i++)                            // 计算校验和
        CS+=buf[i];

    sprintf(buf,"CS=0x%02X",CS);                // 格式化校验和
    MessageBox(this->Handle,buf,"16进制校验和",0); // 显示校验和
}


// 初始化 DLT645 接口
void  TForm1::init645Interface(int Ver)
{
    cbDlt645Read->Clear();                       // 清空下拉列表
    if(Ver==2007) {                              // 如果是 2007 版本
        // 添加 2007 版本的抄表项
        cbDlt645Read->AddItem("当前正向有功总电能",        (TObject*)0x00010000);
        // ... 其他抄表项
    }
    else if( Ver==1997){                         // 如果是 1997 版本
        // 添加 1997 版本的抄表项
        cbDlt645Read->AddItem("当前正向有功总电能",     (TObject*)0x9010);
        // ... 其他抄表项
    }
    cbDlt645Read->ItemIndex = 0;                // 设置默认选中项
}


// 设置电表地址
void SetA(char *strA, char *A)
{
    uint64_t a;
    strA[12]=0;
    sscanf(strA,"%I64X",&a);                // 将字符串转换为 64 位十六进制数
    memcpy(A,(char*)&a,6);                   // 拷贝地址到缓冲区
}

// 计算校验码
unsigned char CS(unsigned char *str, int len)
{
    unsigned char s = 0;
    int i=0;
    for(i=0;i<len;i++)
        s+=str[i];
    return s;
}


// 切换 DLT645 版本
void __fastcall TForm1::ck2007Click(TObject *Sender)
{
    init645Interface(ck2007->Checked?2007:1997); // 根据复选框状态初始化 DLT645 接口
}


// 读取电表数据
void __fastcall TForm1::btDlt645ReadClick(TObject *Sender)
{
    char buf[200];
    int Hsize   = sizeof(DLT645_HEAD), Tsize = sizeof(DLT645_TAIL);
    int DIsize  = ck2007->Checked?4:2 ;
    DLT645_HEAD    *pH = (DLT645_HEAD*)buf;
    unsigned char  *pD = (unsigned char*)(buf+Hsize);
    DLT645_TAIL    *pT = (DLT645_TAIL*)(buf+Hsize+DIsize);
    unsigned int DI = (int)(cbDlt645Read->Items->Objects[cbDlt645Read->ItemIndex]); // 获取要读取的数据标识符
    int i ;

    lbMeterRes->Caption = "...    " ;              // 设置结果标签文本

    // 确认接收者
    MYINFO *ptinfo;
    int index = clbUsers->ItemIndex ;             // 获取目标用户索引
    if(index<0){                                // 如果未选择目标用户
        ShowMsg("请选择目标用户!");
        MessageBox(0,"请选择目标用户!",0,0);
        return ;
    }


    pH->F0 = 0x68;                                 // 构建 DLT645 数据包
    SetA(edAddr->Text.c_str(), pH->A);            // 设置电表地址
    pH->F1 = 0x68;
    pH->C  = ck2007->Checked?0x11:0x01;          // 设置控制码
    pH->L  = DIsize;                              // 设置数据长度
    memcpy(pD, &DI,DIsize);                       // 拷贝数据标识符
    for(i=0;i<DIsize;i++)
        pD[i]=pD[i]+0x33 ;                     // 数据加密
    pT->CS = CS(buf,Hsize+DIsize);                // 计算校验码
    pT->F2 = 0x16 ;

    ptinfo = (MYINFO*)(clbUsers->Items->Objects[index]); // 获取目标用户信息
    SendCmd(g_sock,CMD_METER, g_myinfo.id,ptinfo->id,   // 发送抄表命令
            buf,Hsize+DIsize+Tsize, SERVER_IP, SERVER_PORT );
}



// 计算 CRC16 校验码
void __fastcall TForm1::CRC161Click(TObject *Sender)
{
    unsigned char buf[1000];
    unsigned int crc = 0xFFFF;
    int len,pos,i;

    len = Str2Hex(edComSendBox->SelText.c_str(),buf,1000); // 将选中的文本转换为十六进制

    for ( pos = 0; pos < len; pos++)                   // 计算 CRC16 校验码
    {
        crc ^= (unsigned int)buf[pos];
        for ( i = 8; i != 0; i--)
        {
            if ((crc & 0x0001) != 0)
            {
                crc >>= 1;
                crc ^= 0xA001;
            }
            else
            {
                crc >>= 1;
            }
        }
    }

    crc = ((crc & 0x00ff) << 8) | ((crc & 0xff00) >> 8); // 高低字节转换

    sprintf(buf,"crc=0x%04X",crc);                // 格式化 CRC16 校验码
    MessageBox(this->Handle,buf,"16进制CRC16",0);   // 显示 CRC16 校验码
}


void __fastcall TForm1::Button3Click(TObject *Sender) // 发送 Modbus-RTU 命令
{
    char buf[200]={ 0x01,0x04 ,0x01 ,0x90 ,0x00 ,0x01 ,0x30 ,0x1B } ; // Modbus-RTU 命令
    MYINFO *ptinfo;
    int index = clbUsers->ItemIndex ;                 // 获取目标用户索引
    if(index<0){                                // 如果未选择目标用户
        ShowMsg("请选择目标用户!");
        MessageBox(0,"请选择目标用户!",0,0);
        return ;
    }

    ptinfo = (MYINFO*)(clbUsers->Items->Objects[index]); // 获取目标用户信息
    SendCmd(g_sock,CMD_METER, g_myinfo.id,ptinfo->id,    // 发送 Modbus-RTU 命令
            buf,8, SERVER_IP, SERVER_PORT );
}


void __fastcall TForm1::Panel4DblClick(TObject *Sender) // 双击 Panel4 启动 UDP 服务器
{
    WinExec("UDPS.exe",SW_SHOWNOACTIVATE);           // 启动 UDP 服务器程序
}


// 开始/停止 ICM 数据读取
void __fastcall TForm1::btICMStartClick(TObject *Sender)
{
    static int reading = 0;
    reading = 1-reading ;
    tmrICMSender->Enabled = reading?true:false;         // 启用/禁用 ICM 数据发送计时器
    btICMStart->Caption = reading?"停止":"连续读取";     // 更新按钮文本
}


// ICM 数据发送计时器事件
void __fastcall TForm1::tmrICMSenderTimer(TObject *Sender)
{
    char buf[200];
    MYINFO *ptinfo;
    int index = clbUsers->ItemIndex ;                 // 获取目标用户索引
    if(index<0){                                // 如果未选择目标用户
        ShowMsg("ICM连续读取：请选择目标用户!");
        btICMStartClick(NULL);                   // 停止 ICM 数据读取
        return;
    }

    ptinfo = (MYINFO*)(clbUsers->Items->Objects[index]); // 获取目标用户信息
    SendCmd(g_sock,CMD_ICM, g_myinfo.id,ptinfo->id,   // 发送 ICM 数据请求命令
            NULL,0, SERVER_IP, SERVER_PORT );
}


// 创建内存画布
void TForm1::CreateMemCanvas(int width, int height)
{
    m_canvas = new TCanvas;
    m_canvas->Font->Name="宋体";
    HDC hScrDc = ::GetDC(NULL);
    if (width<1500&&height<1500)
        m_hBmp = ::CreateCompatibleBitmap(hScrDc, width,height);
    else
        m_hBmp = ::CreateCompatibleBitmap(hScrDc, 1500,1500);
    m_hMemDc = ::CreateCompatibleDC(NULL);
    ::SelectObject(m_hMemDc,m_hBmp);
    ::ReleaseDC(NULL,hScrDc);
    m_canvas->Handle = m_hMemDc;
}

// 释放内存画布
void TForm1::ReleaseMemCanvas()
{
    if(m_canvas){
        m_canvas->Handle = NULL;
        ::DeleteObject(m_hBmp);
        ::DeleteDC(m_hMemDc);
    }
}

// 绘制圆圈
void TForm1::Circle(int x,int y,int c)
{
    if(m_canvas) {
        m_canvas->Pen->Color=c;
        m_canvas->Ellipse(x-1,y-1, x+1,y+1);
    }
}


// ICM 数据绘图计时器事件
void __fastcall TForm1::tmrICMPlotTimer(TObject *Sender)
{
    int i,pos;
    int X0=10, YD=90, x,y;
    ICM_ACT *pact;
    int W = PaintBoxICM->ClientWidth, H = PaintBoxICM->ClientHeight;
    float SCALE=4.0;
    char *name[7] = {"accX","accY","accZ","gyroX","gyroY","gyroZ","temp"};

    m_canvas->Brush->Color = clBtnFace;                     // 设置背景颜色
    m_canvas->FillRect(PaintBoxICM->ClientRect);           // 填充背景

    m_canvas->Pen->Color = clBlack;                         // 设置画笔颜色
    for(i=0;i<7;i++) {                                     // 绘制坐标系
        x = X0; y = YD*(i+1);
        m_canvas->MoveTo(x,y); m_canvas->LineTo((int)(x+ICM_BUFSIZE*SCALE), y);
        m_canvas->MoveTo(x,y); m_canvas->LineTo(x,y-YD+5);
        m_canvas->TextOut(x+5,y-YD+10,name[i]);         // 绘制标签
    }

    for(i=0;i<ICM_BUFSIZE;i++) {                           // 绘制 ICM 数据波形
        pos = (gICM_pos+i)%ICM_BUFSIZE;
        pact=  gICM_acts+pos;
        x = X0+i*SCALE;
        Circle(x,1*YD-pact->accel_x_act*50, clMaroon);   // 绘制 accX
        // ... 绘制其他 ICM 数据
    }

    PaintBoxICM->Canvas->CopyRect(PaintBoxICM->ClientRect,    // 将内存画布内容拷贝到 PaintBox
                                m_canvas,PaintBoxICM->ClientRect);
}




// ... Unit1.h 的注释略，与 Unit1.cpp 中的声明对应
//---------------------------------------------------------------------------

#ifndef Unit1H
#define Unit1H
// 防止头文件重复包含

//---------------------------------------------------------------------------
#include <Classes.hpp>
#include <Controls.hpp>
#include <StdCtrls.hpp>
#include <Forms.hpp>
#include <ExtCtrls.hpp>
#include <ComCtrls.hpp>
#include <Menus.hpp>
#include <ImgList.hpp>
// 包含必要的 VCL 头文件

//---------------------------------------------------------------------------
class TForm1 : public TForm  // 定义 TForm1 类，继承自 TForm
{
__published:    // IDE 管理的组件

    // ...  各种控件的声明
    // 例如：TButton *btLogin;  // 登录按钮

    // 事件处理函数的声明
    void __fastcall btLoginClick(TObject *Sender);    // 登录按钮点击事件处理函数
    // ... 其他事件处理函数

private:    // 用户声明
    TCanvas* m_canvas;      // 画布指针
    HBITMAP  m_hBmp;       // 位图句柄
    HDC      m_hMemDc;     // 设备上下文句柄

public:        // 用户声明
    __fastcall TForm1(TComponent* Owner);    // 构造函数
    void CreateMemCanvas(int width, int height);  // 创建内存画布
    void ReleaseMemCanvas();                     // 释放内存画布

    void  Circle(int x,int y, int c );         // 绘制圆圈函数
    void  ProcessPkt( int sock, char *buf, int len, char *ip, int port );  // 处理数据包函数
    void  init645Interface(int Ver);                // 初始化 DLT645 接口函数
    int   BuildDLT645( char *buf ) ;                 // 构建 DLT645 数据包函数 (未使用)
};
//---------------------------------------------------------------------------
extern PACKAGE TForm1 *Form1;  // 声明 Form1 的全局指针
//---------------------------------------------------------------------------
#endif
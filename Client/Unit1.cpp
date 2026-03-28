//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop
#include "stdint.h"
#include "Unit1.h"
#include<winbase.h>

//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TForm1 *Form1;
//---------------------------------------------------------------------------


#include "winsock.h"
#include "stdio.h"


#define FLAG  0x12344321
#define REPLY 0x80
///
#define CMD_LOGIN  0x01
#define CMD_LOGOFF 0x02
#define CMD_KEEP   0x03
#define CMD_METER  0x04
#define CMD_TEXT   0x05
#define CMD_ICM    0x06
//
//
//
#define TYPE_USER    0x00
#define TYPE_DEVICE  0x01
//

////////////////////////////////
#pragma pack(1)

typedef struct {
	unsigned int  flag;  // FLAG
	unsigned int  sid;   // 
	unsigned int  did;   // 
	unsigned char cmd;   // CMD_LOGIN,CMD_LOGOFF,CMD_KEEP, CMD_RELAY
} PKTH;
//.....自定义数据部分....

typedef struct {
	unsigned int  id; //初始为0
	unsigned char type; //TYPE_USER, TYPE_DEVICE
	unsigned char name[20];
	unsigned char pwd[20];
	char rsv[26];
} MYINFO;

/////抄表/////////  for DLT645 //////////////
typedef struct {
	unsigned char F0; //0x68
        unsigned char A[6];//地址域
	unsigned char F1; //0x68
	unsigned char C;  //控制码
	unsigned char L;  //数据域长度
} DLT645_HEAD;
//.....数据域.....
typedef struct {
	unsigned char CS; //校验码
        unsigned char F2; //0x16
} DLT645_TAIL;
////////////////////////////////////////////

typedef struct{
	float accel_x_act;
	float accel_y_act;
	float accel_z_act;
	float gyro_x_act;
	float gyro_y_act;
	float gyro_z_act;
	float temp_act;
} ICM_ACT ;

#pragma pack()

////////////////////////////////
int  MY_PORT     = 3000;
int  SERVER_PORT = 1969;
char SERVER_IP[64];//

unsigned int T0 = 0;  //keep live ..
HANDLE  g_hThread=NULL;
SOCKET  g_sock=INVALID_SOCKET;
MYINFO  g_myinfo ;
///////
#define ICM_BUFSIZE 300
ICM_ACT gICM_acts[ICM_BUFSIZE];
int     gICM_pos = 0;
//
HANDLE hCom = INVALID_HANDLE_VALUE ;    //for DTL645
///


bool appclosing = false;
void ShowMsg(char *txt){
    if( !appclosing )
      Form1->mmMsg->Lines->Add(txt);
}
void ShowDltMsg(char *txt){
    if( !appclosing )
      Form1->mmMeter->Lines->Add(txt);
}
//
int StartSock( void )
{
  	WSADATA wsaData;
  	if( WSAStartup( MAKEWORD( 1,1 ), &wsaData )!=0){
  	    ShowMsg("\nWSAStartup failed!");
  	    return -1;
  	}
  	ShowMsg("\nStartSock OK!");
  	return 1;
}

int CreateSocket(bool isTCP=true)
{
    SOCKET sock = socket(AF_INET, isTCP?SOCK_STREAM:SOCK_DGRAM,0);
    if(sock==INVALID_SOCKET){
    	ShowMsg("\nCreate sock failed!");
    	return -1;
    }
    ShowMsg("\nCreate sock OK!");
    return sock;
}

int BindSocket( SOCKET s, int port )
{
    int res;
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY); //=0
    res = bind(s,(SOCKADDR *)&addr,sizeof(addr));
    if(res==SOCKET_ERROR) { //-1
        ShowMsg("\nbind failed!");
       	return -1;
    }
    ShowMsg("\nBindSocket OK!");
    return 1;
}


int SendTo(SOCKET s, char *buf,int len, char *strIP, int port )
{
    struct sockaddr_in addr;
    int res;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(strIP);
    res = sendto(s,buf,len,0, (SOCKADDR *)&addr,sizeof(addr));
    if(res<len) { //-1
        ShowMsg("\nsendto failed!");
       	return -1;
    }
    return res;
}


int RecvFrom(SOCKET s, char *buf,int len, char *strIP, int *port)
{
    int res,addrlen;
    struct sockaddr_in addr;
    addrlen = sizeof(SOCKADDR);
    res = recvfrom(s,buf,len, 0, (SOCKADDR*)&addr,&addrlen);
    if(res<=0) {
    	//ShowMsg("\nRecvFrom failed code=%d !",WSAGetLastError());
    	return -1;
    }
    *port = ntohs(addr.sin_port);
    strcpy(strIP,inet_ntoa(addr.sin_addr));
    return res;
}


int need2recv(int sock)
{
  int res = 0 ;
  struct timeval to;
  fd_set rs;
  FD_ZERO(&rs); //清空集合
  FD_SET(sock,&rs); //将s 添加到集合fdread中
  to.tv_sec  = 0;   //设置超时时间
  to.tv_usec = 0;
  select(0,&rs,NULL,NULL,&to); //检测
  if(FD_ISSET(sock,&rs))
     res=1;
  return res;
}



void SendCmd(int sock, char cmd, int sid, int did, char *dat, int datlen, char *ip, int port )
{
    char buf[100000];
    PKTH *pH = (PKTH*)buf;
    char *pdat = (char *)(buf+sizeof(PKTH)) ;
    pH->flag= FLAG;
    pH->cmd = cmd;
    pH->sid = sid;
    pH->did = did;
    if(datlen>0){
    	memcpy((char*)pdat, (char*)dat, datlen);
    }
    SendTo(sock, buf, sizeof(PKTH)+datlen,ip, port ) ;
    T0 = GetTickCount();
}


////////////////////////////////////////

__fastcall TForm1::TForm1(TComponent* Owner)
        : TForm(Owner)
{
   m_canvas = NULL  ;
}
//---------------------------------------------------------------------------



void TForm1::ProcessPkt( int sock, char *buf, int pktlen, char *ip, int port )
{
        PKTH *pH ;
	int i,j,res;
        char t[1000];
	//
	if(!buf)
	   return;
	pH = (PKTH*)buf;
	if(pH->flag!=FLAG)
	   return;

	if((pH->cmd&0x7F)==CMD_LOGIN)
        {
             MYINFO *ptinfo;
             MYINFO *pinfo = (MYINFO*) (((char*)pH)+sizeof( PKTH ));
             int cnt = clbUsers->Count;

             sprintf(t,"CMD_LOGIN sid=%d, did=%d. ", pH->sid,pH->did) ;
             ShowMsg(t);

             //查找是否已存在 pinfo->id
             for(i=0;i<cnt;i++){
                 ptinfo = (MYINFO*)(clbUsers->Items->Objects[i]);
                 if(ptinfo){
                      if(ptinfo->id== pinfo->id)
                         break;
                 }
             }
             //如果不存在,则添加
             if(i==cnt){
                 ptinfo = new  MYINFO;
                 memcpy((char*)ptinfo,(char*)pinfo,sizeof(MYINFO));
                 if(pH->did == ptinfo->id ){   // 如果是对自己LOGIN的 回应，则拷贝到全局变量
                     memcpy(&g_myinfo,ptinfo,sizeof(MYINFO));
                     sprintf(t,"%s(本人) %s",(char*)ptinfo->name,ptinfo->type==0?"":"(设备)");
                 }
                 else
                     sprintf(t,"%s %s",(char*)ptinfo->name,ptinfo->type==0?"":"(设备)");
                 j = clbUsers->Items->Add(t);
                 clbUsers->Items->Objects[j] =(TObject*)ptinfo;
             }
             tmrKeepLive->Enabled=true ;
	}
	else if((pH->cmd&0x7F)==CMD_LOGOFF)
        {
             sprintf(t,"CMD_LOGOFF sid=%d, did=%d. ", pH->sid,pH->did) ;
             ShowMsg(t);
             MYINFO *ptinfo;
             int cnt = clbUsers->Count;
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
	else if((pH->cmd&0x7F)==CMD_KEEP)
        {
            //sprintf(t,"CMD_KEEP sid=%d, did=%d. ", pH->sid,pH->did) ;
            //ShowMsg(t);
	}
	else if((pH->cmd&0x7F)==CMD_TEXT)
        {
            char *pdat = buf+sizeof( PKTH );
            //sprintf(t,"CMD_TEXT %d-->%d, dat:%s ", pH->sid,pH->did, pdat);
            //ShowMsg(t);
            mmMsg->Lines->Add(pdat);
	}
        else if((pH->cmd&0x7F)==CMD_ICM)
        {
             ICM_ACT *pact = (ICM_ACT*)(buf+sizeof( PKTH ));
             gICM_acts[gICM_pos] = *pact ;
             gICM_pos = (gICM_pos+1)% ICM_BUFSIZE ;
             sprintf(t,"CMD_ICM: ax=%.3f,ay=%.3f,az=%.3f , gx=%.3f,gy=%.3f,gy=%.3f , t=%.3f",
                  pact->accel_x_act,
                  pact->accel_y_act,
                  pact->accel_z_act,
                  pact->gyro_x_act,
                  pact->gyro_y_act,
                  pact->gyro_z_act,
                  pact->temp_act );
             lbICMMsg->Caption  = t  ;
        }
	else if((pH->cmd&0x7F)==CMD_METER)
        {
            char isReply = pH->cmd&0x80 ;
            unsigned char *pdat = buf+sizeof( PKTH ); //pdat: 645 pkt
            DWORD i, pos = 0,datlen = pktlen-sizeof( PKTH );
            //
            sprintf(t,"CMD_METER(%s):",isReply?"Reply":"Foward");
            ShowDltMsg(t);
            for(i=0;i<datlen;i++){
                pos+=sprintf(t+pos,"%02X ",pdat[i]);
            }
            ShowDltMsg(t);
            if(pH->cmd&0x80) //reply
            {
                 //DLT645 协议
                 if(  *pdat== 0xFE || *pdat == 0x68 )
                 {
                      DLT645_HEAD   *pH645;
                      unsigned char *pD645;

                      //
                      while( *pdat == 0xFE )
                         pdat++;
                      pH645 = (DLT645_HEAD*)pdat ;
                      pD645 = pdat+sizeof(DLT645_HEAD);
                      //解析645数据///////////////
                      for(i=0;i<pH645->L;i++)
                          pD645[i]=pD645[i]-0x33;

                      if(ck2007->Checked) //2007
                      {
                           unsigned int DI = *((unsigned int*)pD645);
                           pD645+=4;//skip DI
                           if( DI == (unsigned int)0x00010000 ){  // 电能量
                               sprintf(t, "结果 = %02X%02X%02X.%02X kWh   ", pD645[3],pD645[2],pD645[1],pD645[0] );
                               ShowDltMsg(t);lbMeterRes->Caption = t;
                           }
                           else if( DI == (unsigned int )0x02010100 ){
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
                           unsigned short DI = *((unsigned short*)pD645);
                           pD645+=2;//skip DI
                           if( DI == (unsigned short)0x9010 ){ //电能量
                               sprintf(t, "总电能 = %02X%02X%02X.%02X kWh   ", pD645[3],pD645[2],pD645[1],pD645[0] );
                               ShowDltMsg(t);lbMeterRes->Caption = t;
                           }
                           else if( DI == (unsigned short)0xB611 ){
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
                 else
                 {
                     //读 某相 电压
                     if( pdat[1]==0x01 || pdat[1]==0x04) //read Reg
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
            else //forward
            {
                 char rbuf[300];
                 //串口通信
                 if( hCom != INVALID_HANDLE_VALUE){
                     bool comstate0 = tmrReadCom->Enabled;
                     tmrReadCom->Enabled = false;
                     WriteFile(hCom, (char*)pdat, datlen, &datlen, NULL);
                     Sleep(400);
                     res = ReadFile(hCom, rbuf, sizeof(rbuf), &datlen, NULL);
                     tmrReadCom->Enabled = comstate0;
                     sprintf(t,"Read Com,len=%d ",datlen);
                     ShowDltMsg(t);
                     if(datlen>0){
                          SendCmd(g_sock,CMD_METER|REPLY, pH->did, pH->sid,  //sid，did 对调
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
//---------------------------------------------------------------------------

void __fastcall TForm1::Button1Click(TObject *Sender)
{
    pnSetup->Align = alClient ; 
    pnSetup->Visible = true;
}
//---------------------------------------------------------------------------

void __fastcall TForm1::Button2Click(TObject *Sender)
{
    pnSetup->Visible = false;
}
//---------------------------------------------------------------------------


void __fastcall TForm1::btLoginClick(TObject *Sender)
{
    int i;
    MYINFO *pmyinfo;
    //
    if(g_sock==INVALID_SOCKET)
    {
        SERVER_PORT = edServerPort->Text.ToInt();
        MY_PORT     = edLocalPort->Text.ToInt();;
        strcpy(SERVER_IP, edServerIP->Text.c_str());
        //
	g_sock = CreateSocket(false);
	if(g_sock==INVALID_SOCKET)
		return;
	if(BindSocket(g_sock,MY_PORT)<0) {
             closesocket(g_sock);
             g_sock=INVALID_SOCKET;
             MessageBox(NULL,"绑定套接字失败!",NULL,0);
      	     return;
        }
        //login
        strcpy(g_myinfo.name,edUserName->Text.c_str());
        strcpy(g_myinfo.pwd, edUserPwd->Text.c_str());
        g_myinfo.type = cbDeviceType->ItemIndex ;
        SendCmd(g_sock,CMD_LOGIN, 0,0,(char*)&g_myinfo,sizeof(MYINFO), SERVER_IP, SERVER_PORT  ) ;
        //
        btLogin->Caption ="退出";
        tmrReciever->Enabled = true ;
    }
    else
    {
        SendCmd(g_sock,CMD_LOGOFF, g_myinfo.id, 0 ,NULL,0,SERVER_IP, SERVER_PORT  );
        tmrKeepLive->Enabled=false;
        tmrReciever->Enabled=false;
        Sleep(100);
	closesocket(g_sock);
        g_sock = INVALID_SOCKET ;
        // clear box
        for(i=0;i<clbUsers->Count;i++) {
            pmyinfo = (MYINFO*)(clbUsers->Items->Objects[i]);
            clbUsers->Items->Objects[i] = NULL;
            delete pmyinfo;
        }
        clbUsers->Clear();
        //
        btLogin->Caption ="登录";
     }

}
//---------------------------------------------------------------------------

void __fastcall TForm1::FormCreate(TObject *Sender)
{
    StartSock( );
    init645Interface(ck2007->Checked?2007:1997); // DLT645-1997
    //
    srand(time(NULL));
    MY_PORT = rand()%64000+1000;
    edLocalPort->Text = MY_PORT ;
}
//---------------------------------------------------------------------------
void __fastcall TForm1::FormClose(TObject *Sender, TCloseAction &Action)
{
   appclosing=true ;
   ShowMsg("\n程序结束!\n\n");
   if(g_sock!=INVALID_SOCKET)
       btLoginClick(NULL);  //Logoff
   WSACleanup( );
}
//---------------------------------------------------------------------------
void __fastcall TForm1::FormDestroy(TObject *Sender)
{
   if(m_canvas)
      ReleaseMemCanvas();
}
//---------------------------------------------------------------------------

void __fastcall TForm1::tmrKeepLiveTimer(TObject *Sender)
{
    if( g_myinfo.id )
        SendCmd(g_sock,CMD_KEEP, g_myinfo.id,0, 0,0, SERVER_IP, SERVER_PORT );
}
//---------------------------------------------------------------------------


void __fastcall TForm1::tmrRecieverTimer(TObject *Sender)
{
	char strIP[20],buf[100000];
	int  port,len;
        if(need2recv(g_sock))
        {
            //memset(buf,0,100000);
            len = RecvFrom(g_sock,(char*)buf,100000,strIP,&port);
            if(len>0)
	        ProcessPkt( g_sock, buf, len, strIP, port ) ;
        }
        else {
            //ShowMsg("\n not need2recv");
            Sleep(1);
        }
}
//---------------------------------------------------------------------------


void __fastcall TForm1::btTextSendClick(TObject *Sender)
{
     MYINFO *ptinfo;
     int index = clbUsers->ItemIndex ;
     if(index<0){
         ShowMsg("请选择目标用户!");
         MessageBox(0,"请选择目标用户!",0,0);
         return ;
     }
     ptinfo = (MYINFO*)(clbUsers->Items->Objects[index]);
     SendCmd(g_sock,CMD_TEXT, g_myinfo.id,ptinfo->id,
             edMsg->Text.c_str(),edMsg->Text.Length()+1, SERVER_IP, SERVER_PORT );
}
//---------------------------------------------------------------------------

void __fastcall TForm1::FormResize(TObject *Sender)
{
   edMsg->Width =  Panel5->Width - Panel6->Width-40;
   edComSendBox->Width = Panel10->Width - 112;
   if(m_canvas)
      ReleaseMemCanvas();
   CreateMemCanvas(PaintBoxICM->Width, PaintBoxICM->Height) ;
}
//---------------------------------------------------------------------------




////////////////////    COM        ////////////////////////////////////
/////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////////////////////////////
//
int Str2Hex(char *str, char *buf, int bufsize)
{
	int v, i= 0; 	
	char *p = strtok (str," ");
        if(!buf || !bufsize)
           return 0;
	while(p!=NULL) {
		sscanf(p,"%x",&v);  
		if(i<bufsize){
		   buf[i] = v; i++;
		}
		else
		   break;
		printf("%s\n",p);
		p = strtok(NULL," ");
	}	
	return i;
}


void __fastcall TForm1::btOpenComClick(TObject *Sender)
{
    COMMTIMEOUTS TimeOuts;
    AnsiString comname = "\\\\.\\";   //为了支持>9的大串口号
    BYTE  parity[3]={ NOPARITY, EVENPARITY, ODDPARITY};
    //
    comname = comname + edComPort->Text ;
    if( hCom == INVALID_HANDLE_VALUE){
	hCom = CreateFile( comname.c_str(), //COM1口
		GENERIC_READ|GENERIC_WRITE,     //允许读写
		0,                //指定共享属性，由于串口不能共享，所以该参数必须为0
		NULL,
		OPEN_EXISTING,   //打开而不是创建
		FILE_ATTRIBUTE_NORMAL, //属性描述，该值为FILE_FLAG_OVERLAPPED，表示使用异步I/O，该参数为0，表示同步I/O操作
		NULL);
	if (hCom == INVALID_HANDLE_VALUE) {
		mmComTest->Lines->Add("打开COM失败!\n");
		return ;
	}
	mmComTest->Lines->Add("COM打开成功！\n");

	SetupComm(hCom, 1024, 1024); //输入缓冲区和输出缓冲区的大小都是1024

	//设定读超时
	TimeOuts.ReadIntervalTimeout = MAXDWORD;//读间隔超时
	TimeOuts.ReadTotalTimeoutMultiplier = 0;//读时间系数
	TimeOuts.ReadTotalTimeoutConstant = 0;//读时间常量
	//设定写超时
	TimeOuts.WriteTotalTimeoutMultiplier = 1;//写时间系数
	TimeOuts.WriteTotalTimeoutConstant = 1;//写时间常量
	SetCommTimeouts(hCom, &TimeOuts); //设置超时
 
	/*****************************************配置串口***************************/
	DCB dcb;
	GetCommState(hCom, &dcb);
	dcb.BaudRate = edComRate->Text.ToInt(); //波特率为9600
	dcb.ByteSize = 8; //每个字节有8位
	dcb.Parity = parity[cbParity->ItemIndex ];//NOPARITY; //无奇偶校验位
	dcb.StopBits = ONESTOPBIT; //一个停止位
	SetCommState(hCom, &dcb);
        //
        btOpenCom->Caption = "关闭串口";
        tmrReadCom->Enabled = true;
    }
    else{
        tmrReadCom->Enabled = false;
	CloseHandle(hCom);
        hCom  = INVALID_HANDLE_VALUE ;
        btOpenCom->Caption = "打开串口";
        mmComTest->Lines->Add("COM关闭！\n");
    }
}
//---------------------------------------------------------------------------

void __fastcall TForm1::tmrReadComTimer(TObject *Sender)
{
    bool res;
    char rbuf[1000],showbuf[1000];
    unsigned long len; //实际读取的字节数
    if(hCom  == INVALID_HANDLE_VALUE)
        return;
    memset(rbuf,0,1000);
    res = ReadFile(hCom, rbuf, sizeof(rbuf), &len, NULL);
    if(!res) {
    	mmComTest->Lines->Add("读串口失败!");
    	return ;
    }
    if(len>0){
        int pos = 0, i ;
        mmComTest->Lines->Add("串口接收：");
        if(cbHexShow->Checked){
          for(i=0;i<len;i++)
             pos+=sprintf(showbuf+pos,"%02X ",(unsigned char)(rbuf[i]));
          mmComTest->Lines->Add(showbuf );
        }
        else
          mmComTest->Lines->Add(rbuf);
    }
}
//---------------------------------------------------------------------------
void __fastcall TForm1::btComSendClick(TObject *Sender)
{
    bool res;
    char buf[1000],showbuf[1000];
    unsigned long len,slen ; 
    if(hCom  == INVALID_HANDLE_VALUE)
        return;
    strcpy(buf, edComSendBox->Text.c_str());
    len =  strlen(buf) ;
    mmComTest->Lines->Add("串口发送:");
    if(cbHexSend->Checked){
       int pos = 0, i ;
       len = Str2Hex(buf,buf,1000);
       for(i=0;i<len;i++)
          pos+=sprintf(showbuf+pos,"%02X ",(unsigned char)(buf[i]));
       mmComTest->Lines->Add(showbuf );
    }
    else
       mmComTest->Lines->Add(buf);
    res = WriteFile(hCom, buf,len, &slen, NULL);
    if(!res || len!=slen) {
        mmComTest->Lines->Add("发送失败");
    }

}
//---------------------------------------------------------------------------

void __fastcall TForm1::edComSendBoxMouseDown(TObject *Sender,
      TMouseButton Button, TShiftState Shift, int X, int Y)
{
     TPoint p = TPoint(X,Y);
     if(edComSendBox->SelText.Length()==0)
        return ;
     p = edComSendBox->ClientToScreen(p);
     if(Button==mbRight  && Shift.Contains(ssCtrl))
         pmMenuCS->Popup(p.x,p.y);
}
//---------------------------------------------------------------------------

void __fastcall TForm1::CS1Click(TObject *Sender)
{
     unsigned char buf[1000],CS=0;
     int len,i;
     len = Str2Hex(edComSendBox->SelText.c_str(),buf,1000);
     for(i=0;i<len;i++)
         CS+=buf[i];
     sprintf(buf,"CS=0x%02X",CS);
     MessageBox(this->Handle,buf,"16进制校验和",0);
}
//---------------------------------------------------------------------------



///////////////////////////////////////抄表/////////////////////////////////////////////
//////////////////
////////////////

void  TForm1::init645Interface(int Ver)
{
   cbDlt645Read->Clear();
   if(Ver==2007) {
      cbDlt645Read->AddItem("当前正向有功总电能",        (TObject*)0x00010000);
      cbDlt645Read->AddItem("当前正向有功费率1电能",     (TObject*)0x00010100);
      cbDlt645Read->AddItem("当前正向有功费率2电能",     (TObject*)0x00010200);
      cbDlt645Read->AddItem("当前正向有功费率3电能",     (TObject*)0x00010300);
      cbDlt645Read->AddItem("当前正向有功费率4电能",     (TObject*)0x00010400);
      cbDlt645Read->AddItem("当前正向有功总最大需及时刻",(TObject*)0x01010000);
      cbDlt645Read->AddItem("A相电压",     (TObject*)0x02010100);
      cbDlt645Read->AddItem("B相电压",     (TObject*)0x02010200);
      cbDlt645Read->AddItem("C相电压",     (TObject*)0x02010300);
      cbDlt645Read->AddItem("A相电流",     (TObject*)0x02020100);
      cbDlt645Read->AddItem("B相电流",     (TObject*)0x02020200);
      cbDlt645Read->AddItem("C相电流",     (TObject*)0x02020300);
      cbDlt645Read->AddItem("总功率因数",  (TObject*)0x02060000);
      cbDlt645Read->AddItem("A相功率因数", (TObject*)0x02060100);
      cbDlt645Read->AddItem("B相功率因数", (TObject*)0x02060200);
      cbDlt645Read->AddItem("B相功率因数", (TObject*)0x02060300);
      cbDlt645Read->AddItem("失压总次数及累计时间", (TObject*)0x03010000);
   }
   else if( Ver==1997){
      cbDlt645Read->AddItem("当前正向有功总电能",     (TObject*)0x9010);
      cbDlt645Read->AddItem("当前正向有功费率1电能",  (TObject*)0x9011);
      cbDlt645Read->AddItem("当前正向有功费率2电能",  (TObject*)0x9012);
      cbDlt645Read->AddItem("当前正向有功费率3电能",  (TObject*)0x9013);
      cbDlt645Read->AddItem("当前正向有功费率4电能",  (TObject*)0x9014);
      cbDlt645Read->AddItem("当前正向有功最大需量发生时间", (TObject*)0xB010);
      cbDlt645Read->AddItem("A相电压",     (TObject*)0xB611);
      cbDlt645Read->AddItem("B相电压",     (TObject*)0xB612);
      cbDlt645Read->AddItem("C相电压",     (TObject*)0xB613);
      cbDlt645Read->AddItem("A相电流",     (TObject*)0xB621);
      cbDlt645Read->AddItem("B相电流",     (TObject*)0xB622);
      cbDlt645Read->AddItem("C相电流",     (TObject*)0xB623);
      cbDlt645Read->AddItem("总功率因数",  (TObject*)0xB650);
      cbDlt645Read->AddItem("A相功率因数", (TObject*)0xB651);
      cbDlt645Read->AddItem("B相功率因数", (TObject*)0xB652);
      cbDlt645Read->AddItem("B相功率因数", (TObject*)0xB653);
      cbDlt645Read->AddItem("当前正向有功最大需量发生时间", (TObject*)0xB010);
      cbDlt645Read->AddItem("当前正向有功最大需量发生时间", (TObject*)0xB010);
      cbDlt645Read->AddItem("当前正向有功最大需量发生时间", (TObject*)0xB010);
   }
   cbDlt645Read->ItemIndex = 0;
}

/*
void SetA(char *strA, char *A)
{
    int len = strlen(strA),j=0,c;
    char b[3];
    if(len>12) {
        len=12; strA[len]=0;
    }
    memset(A,0,6);
    while(len>0) {
         if(len>1){
             b[0]=strA[len-2];
             b[1]=strA[len-1] ;
             b[2]=0; len-=2;
         }
         else if(len>0){
             b[0]=strA[len-1];
             b[1]=0; len-=1;
         }
         sscanf(b,"%02X",&c);
         A[j]=c; j+=1;
    }
}
*/

void SetA(char *strA, char *A)
{
    uint64_t a;
    strA[12]=0;
    sscanf(strA,"%I64X",&a);
    memcpy(A,(char*)&a,6);
}

unsigned char CS(unsigned char *str, int len)
{
   unsigned char s = 0;
   int i=0;
   for(i=0;i<len;i++)
       s+=str[i];
   return s;
}


void __fastcall TForm1::ck2007Click(TObject *Sender)
{
   init645Interface(ck2007->Checked?2007:1997);
}
//---------------------------------------------------------------------------

void __fastcall TForm1::btDlt645ReadClick(TObject *Sender)
{
     char buf[200];
     int Hsize   = sizeof(DLT645_HEAD), Tsize = sizeof(DLT645_TAIL);
     int DIsize  = ck2007->Checked?4:2 ; //界面数据
     DLT645_HEAD    *pH = (DLT645_HEAD*)buf;
     unsigned char  *pD = (unsigned char*)(buf+Hsize);
     DLT645_TAIL    *pT = (DLT645_TAIL*)(buf+Hsize+DIsize);
     unsigned int DI = (int)(cbDlt645Read->Items->Objects[cbDlt645Read->ItemIndex]);  //界面数据
     int i ;
     //
     lbMeterRes->Caption = "...    " ;
     //confirm a reciever
     MYINFO *ptinfo;
     int index = clbUsers->ItemIndex ;
     if(index<0){
         ShowMsg("请选择目标用户!");
         MessageBox(0,"请选择目标用户!",0,0);
         return ;
     }
     //build a DLT645 packet.
     pH->F0 = 0x68;
     SetA(edAddr->Text.c_str(), pH->A);
     pH->F1 = 0x68;
     pH->C  = ck2007->Checked?0x11:0x01; //read
     pH->L  = DIsize;
     memcpy(pD, &DI,DIsize);
     for(i=0;i<DIsize;i++)
         pD[i]=pD[i]+0x33 ;
     pT->CS = CS(buf,Hsize+DIsize);
     pT->F2 = 0x16 ;
     //send to server (中转)
     ptinfo = (MYINFO*)(clbUsers->Items->Objects[index]);
     SendCmd(g_sock,CMD_METER, g_myinfo.id,ptinfo->id,
             buf,Hsize+DIsize+Tsize, SERVER_IP, SERVER_PORT );
}
//---------------------------------------------------------------------------


void __fastcall TForm1::CRC161Click(TObject *Sender)
{
     unsigned char buf[1000];
     unsigned int crc = 0xFFFF;
     int len,pos,i;
     len = Str2Hex(edComSendBox->SelText.c_str(),buf,1000);
     for ( pos = 0; pos < len; pos++)
     {
        crc ^= (unsigned int)buf[pos]; // XOR byte into least sig. byte of crc
        for ( i = 8; i != 0; i--)   // Loop over each bit
        {
            if ((crc & 0x0001) != 0)   // If the LSB is set
            {
                crc >>= 1; // Shift right and XOR 0xA001
                crc ^= 0xA001;
            }
            else // Else LSB is not set
            {
                crc >>= 1;    // Just shift right
            }
        }
    }
    //高低字节转换
    crc = ((crc & 0x00ff) << 8) | ((crc & 0xff00) >> 8);

    sprintf(buf,"crc=0x%04X",crc);
    MessageBox(this->Handle,buf,"16进制CRC16",0);
}
//---------------------------------------------------------------------------


void __fastcall TForm1::Button3Click(TObject *Sender)
{
//                     01 04 01 90 00 01 71 CB
     char buf[200]={ 0x01,0x04 ,0x01 ,0x90 ,0x00 ,0x01 ,0x30 ,0x1B } ;
     MYINFO *ptinfo;
     int index = clbUsers->ItemIndex ;
     if(index<0){
         ShowMsg("请选择目标用户!");
         MessageBox(0,"请选择目标用户!",0,0);
         return ;
     }

    ptinfo = (MYINFO*)(clbUsers->Items->Objects[index]);
    SendCmd(g_sock,CMD_METER, g_myinfo.id,ptinfo->id,
             buf,8, SERVER_IP, SERVER_PORT );
}
//---------------------------------------------------------------------------

void __fastcall TForm1::Panel4DblClick(TObject *Sender)
{
   WinExec("UDPS.exe",SW_SHOWNOACTIVATE);
}
//---------------------------------------------------------------------------

void __fastcall TForm1::btICMStartClick(TObject *Sender)
{
    static int reading = 0;
    reading = 1-reading ;
    tmrICMSender->Enabled = reading?true:false;
    btICMStart->Caption = reading?"停止":"连续读取";
}
//---------------------------------------------------------------------------

void __fastcall TForm1::tmrICMSenderTimer(TObject *Sender)
{
     char buf[200];
     MYINFO *ptinfo;
     int index = clbUsers->ItemIndex ;
     if(index<0){
         ShowMsg("ICM连续读取：请选择目标用户!");
         btICMStartClick(NULL);//stop
         return;
     }
     ptinfo = (MYINFO*)(clbUsers->Items->Objects[index]);
     SendCmd(g_sock,CMD_ICM, g_myinfo.id,ptinfo->id,
             NULL,0, SERVER_IP, SERVER_PORT );
}
//---------------------------------------------------------------------------
/*
ICM_ACT gICM_acts[ICM_BUFSIZE];
int     gICM_pos = 0;
*/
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
void TForm1::ReleaseMemCanvas()
{
    if(m_canvas){
        m_canvas->Handle = NULL;
        ::DeleteObject(m_hBmp);
        ::DeleteDC(m_hMemDc);
    }
}

void TForm1::Circle(int x,int y,int c)
{
   if(m_canvas) {
       m_canvas->Pen->Color=c;
       m_canvas->Ellipse(x-1,y-1, x+1,y+1);
   }
}

void __fastcall TForm1::tmrICMPlotTimer(TObject *Sender)
{
    int i,pos;
    int X0=10, YD=90, x,y;
    ICM_ACT *pact;
    int W = PaintBoxICM->ClientWidth, H = PaintBoxICM->ClientHeight;
    float SCALE=4.0;
    char *name[7] = {"accX","accY","accZ","gyroX","gyroY","gyroZ","temp"};
    //
    m_canvas->Brush->Color = clBtnFace;
    m_canvas->FillRect(PaintBoxICM->ClientRect);
    m_canvas->Pen->Color = clBlack;
    for(i=0;i<7;i++) { //坐标系
       x = X0; y = YD*(i+1);
       m_canvas->MoveTo(x,y); m_canvas->LineTo((int)(x+ICM_BUFSIZE*SCALE), y);
       m_canvas->MoveTo(x,y); m_canvas->LineTo(x,y-YD+5);
       m_canvas->TextOut(x+5,y-YD+10,name[i]);
    }
    //波形
    for(i=0;i<ICM_BUFSIZE;i++) {
        pos = (gICM_pos+i)%ICM_BUFSIZE;
        pact=  gICM_acts+pos;
        x = X0+i*SCALE;
        Circle(x,1*YD-pact->accel_x_act*50, clMaroon);
        Circle(x,2*YD-pact->accel_y_act*50, clGreen);
        Circle(x,3*YD-pact->accel_z_act*50, clOlive);
        Circle(x,4*YD-pact->gyro_x_act,  clNavy);
        Circle(x,5*YD-pact->gyro_y_act,  clGreen);
        Circle(x,6*YD-pact->gyro_z_act,  clPurple);
        Circle(x,7*YD-pact->temp_act,    clRed);
    }
   PaintBoxICM->Canvas->CopyRect(PaintBoxICM->ClientRect,
                               m_canvas,PaintBoxICM->ClientRect);
}
//---------------------------------------------------------------------------




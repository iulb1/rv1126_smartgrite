# Client 代码详细讲解

## 📋 项目概述

这个程序是一个用 **C++ Builder** 开发的智能电网电表抄收系统客户端程序。

### 核心功能
- ✅ UDP 网络通信（登录、注销、保活、聊天）
- ✅ 电表协议支持（DLT645-1997/2007、Modbus-RTU）
- ✅ 串口通信（RS485电表连接）
- ✅ ICM传感器数据采集

---

## 🗂️ 文件结构

| 文件 | 说明 |
|------|------|
| `Project1.cpp` | 程序入口点（WinMain） |
| `Unit1.cpp` | 主程序逻辑实现（1018行） |
| `Unit1.h` | 主程序头文件（类定义） |
| `Unit1.dfm` | 窗体界面设计（VCL表单） |
| `Project1.bpr` | Borland项目配置文件 |

---

## 🔑 核心数据结构

### 1. UDP数据包头
```cpp
typedef struct {
    unsigned int flag;  // 固定标志 0x12344321（用于识别数据包）
    unsigned int sid;   // 源ID（发送者）
    unsigned int did;   // 目标ID（接收者）
    unsigned char cmd;  // 命令码
} PKTH;
```

### 2. 用户/设备信息
```cpp
typedef struct {
    unsigned int id;     // ID（初始为0，登录后由服务器分配）
    unsigned char type;  // 类型：0=用户，1=设备
    unsigned char name[20];  // 用户名/设备名
    unsigned char pwd[20];   // 密码
    char rsv[26];       // 保留字段
} MYINFO;
```

### 3. DLT645协议帧头
```cpp
typedef struct {
    unsigned char F0;    // 起始符 0x68
    unsigned char A[6];  // 地址域（6字节BCD码）
    unsigned char F1;    // 起始符 0x68
    unsigned char C;     // 控制码
    unsigned char L;     // 数据域长度
} DLT645_HEAD;
```

### 4. DLT645协议帧尾
```cpp
typedef struct {
    unsigned char CS;    // 校验码
    unsigned char F2;    // 结束符 0x16
} DLT645_TAIL;
```

### 5. ICM传感器数据
```cpp
typedef struct {
    float accel_x_act;  // X轴加速度
    float accel_y_act;  // Y轴加速度
    float accel_z_act;  // Z轴加速度
    float gyro_x_act;   // X轴角速度
    float gyro_y_act;   // Y轴角速度
    float gyro_z_act;   // Z轴角速度
    float temp_act;     // 温度
} ICM_ACT;
```

---

## 📡 命令码定义

| 命令码 | 名称 | 说明 |
|--------|------|------|
| `0x01` | CMD_LOGIN | 登录 |
| `0x02` | CMD_LOGOFF | 注销 |
| `0x03` | CMD_KEEP | 保活（心跳） |
| `0x04` | CMD_METER | 抄表命令 |
| `0x05` | CMD_TEXT | 文本消息 |
| `0x06` | CMD_ICM | ICM传感器数据 |

**注意**：`0x80` 是回复标志，与命令码进行或运算表示这是一个回复消息。

---

## 🚀 程序入口

```cpp
WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    try {
        Application->Initialize();              // 初始化应用程序
        Application->CreateForm(__classid(TForm1), &Form1);  // 创建主窗体
        Application->Run();                     // 运行消息循环
    }
    catch (Exception &exception) {
        Application->ShowException(&exception); // 显示异常
    }
    return 0;
}
```

---

## 🌐 网络通信核心函数

### 1. 初始化Winsock
```cpp
int StartSock(void)
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(1,1), &wsaData) != 0) {
        ShowMsg("\nWSAStartup failed!");
        return -1;
    }
    ShowMsg("\nStartSock OK!");
    return 1;
}
```

### 2. 创建UDP套接字
```cpp
int CreateSocket(bool isTCP=true)
{
    SOCKET sock = socket(AF_INET, isTCP ? SOCK_STREAM : SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        ShowMsg("\nCreate sock failed!");
        return -1;
    }
    ShowMsg("\nCreate sock OK!");
    return sock;
}
```

### 3. 绑定套接字到本地端口
```cpp
int BindSocket(SOCKET s, int port)
{
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);              // 端口转换为网络字节序
    addr.sin_addr.s_addr = htonl(INADDR_ANY); // 绑定到所有本地IP

    int res = bind(s, (SOCKADDR *)&addr, sizeof(addr));
    if (res == SOCKET_ERROR) {
        ShowMsg("\nbind failed!");
        return -1;
    }
    ShowMsg("\nBindSocket OK!");
    return 1;
}
```

### 4. 发送UDP数据
```cpp
int SendTo(SOCKET s, char *buf, int len, char *strIP, int port)
{
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(strIP);

    int res = sendto(s, buf, len, 0, (SOCKADDR *)&addr, sizeof(addr));
    if (res < len) {
        ShowMsg("\nsendto failed!");
        return -1;
    }
    return res;
}
```

### 5. 接收UDP数据
```cpp
int RecvFrom(SOCKET s, char *buf, int len, char *strIP, int *port)
{
    struct sockaddr_in addr;
    int addrlen = sizeof(SOCKADDR);

    int res = recvfrom(s, buf, len, 0, (SOCKADDR*)&addr, &addrlen);
    if (res <= 0) {
        return -1;
    }
    *port = ntohs(addr.sin_port);              // 端口转换为主机字节序
    strcpy(strIP, inet_ntoa(addr.sin_addr));   // IP地址转换为字符串
    return res;
}
```

### 6. 发送命令（封装数据包）
```cpp
void SendCmd(int sock, char cmd, int sid, int did,
             char *dat, int datlen, char *ip, int port)
{
    char buf[100000];
    PKTH *pH = (PKTH*)buf;
    char *pdat = (char *)(buf + sizeof(PKTH));

    pH->flag = FLAG;                          // 设置固定标志
    pH->cmd = cmd;                            // 设置命令码
    pH->sid = sid;                            // 设置源ID
    pH->did = did;                            // 设置目标ID

    if (datlen > 0) {
        memcpy((char*)pdat, (char*)dat, datlen); // 拷贝数据
    }

    SendTo(sock, buf, sizeof(PKTH) + datlen, ip, port);
    T0 = GetTickCount();                      // 更新保活计时器
}
```

---

## 🔄 数据包处理核心逻辑

```cpp
void TForm1::ProcessPkt(int sock, char *buf, int pktlen, char *ip, int port)
{
    PKTH *pH = (PKTH*)buf;

    // 检查数据包标志
    if (pH->flag != FLAG) return;

    // 根据命令码处理不同类型的数据包
    switch (pH->cmd & 0x7F) {  // 屏蔽回复标志位
        case CMD_LOGIN:   // 处理登录
            // 添加用户到列表
            break;
        case CMD_LOGOFF:  // 处理注销
            // 从列表移除用户
            break;
        case CMD_KEEP:    // 保活（心跳）
            // 不做处理
            break;
        case CMD_TEXT:    // 文本消息
            // 显示聊天消息
            break;
        case CMD_ICM:     // ICM传感器数据
            // 处理加速度、陀螺仪数据
            break;
        case CMD_METER:   // 抄表命令
            if (pH->cmd & 0x80) {
                // 处理电表回复（DLT645/Modbus）
            } else {
                // 转发到串口（如果是电表设备）
            }
            break;
    }
}
```

---

## 📊 登录/注销流程

### 登录按钮点击事件
```cpp
void __fastcall TForm1::btLoginClick(TObject *Sender)
{
    if (g_sock == INVALID_SOCKET) {
        // === 登录流程 ===

        // 1. 获取服务器配置
        SERVER_PORT = edServerPort->Text.ToInt();
        MY_PORT = edLocalPort->Text.ToInt();
        strcpy(SERVER_IP, edServerIP->Text.c_str());

        // 2. 创建UDP套接字
        g_sock = CreateSocket(false);  // false表示UDP

        // 3. 绑定到本地端口
        if (BindSocket(g_sock, MY_PORT) < 0) {
            closesocket(g_sock);
            g_sock = INVALID_SOCKET;
            MessageBox(NULL, "绑定套接字失败!", NULL, 0);
            return;
        }

        // 4. 构建登录信息
        strcpy(g_myinfo.name, edUserName->Text.c_str());
        strcpy(g_myinfo.pwd, edUserPwd->Text.c_str());
        g_myinfo.type = cbDeviceType->ItemIndex;

        // 5. 发送登录命令
        SendCmd(g_sock, CMD_LOGIN, 0, 0,
                (char*)&g_myinfo, sizeof(MYINFO),
                SERVER_IP, SERVER_PORT);

        // 6. 更新UI和启动接收计时器
        btLogin->Caption = "退出";
        tmrReciever->Enabled = true;
    }
    else {
        // === 注销流程 ===

        // 1. 发送注销命令
        SendCmd(g_sock, CMD_LOGOFF, g_myinfo.id, 0,
                NULL, 0, SERVER_IP, SERVER_PORT);

        // 2. 停止计时器
        tmrKeepLive->Enabled = false;
        tmrReciever->Enabled = false;
        Sleep(100);

        // 3. 关闭套接字
        closesocket(g_sock);
        g_sock = INVALID_SOCKET;

        // 4. 清空用户列表
        for (int i = 0; i < clbUsers->Count; i++) {
            MYINFO *pmyinfo = (MYINFO*)(clbUsers->Items->Objects[i]);
            delete pmyinfo;
        }
        clbUsers->Clear();

        // 5. 更新UI
        btLogin->Caption = "登录";
    }
}
```

---

## 💬 保活机制

```cpp
void __fastcall TForm1::tmrKeepLiveTimer(TObject *Sender)
{
    if (g_myinfo.id) {
        // 定期发送保活命令（心跳）
        SendCmd(g_sock, CMD_KEEP, g_myinfo.id, 0,
                0, 0, SERVER_IP, SERVER_PORT);
    }
}
```

---

## 📡 数据接收处理

```cpp
void __fastcall TForm1::tmrRecieverTimer(TObject *Sender)
{
    char strIP[20], buf[100000];
    int port, len;

    // 检查是否有数据可读（非阻塞）
    if (need2recv(g_sock)) {
        len = RecvFrom(g_sock, (char*)buf, 100000, strIP, &port);
        if (len > 0) {
            // 处理接收到的数据包
            ProcessPkt(g_sock, buf, len, strIP, port);
        }
    } else {
        Sleep(1);  // 避免CPU占用过高
    }
}
```

---

## ⚡ DLT645协议实现

### 1. 初始化DLT645接口
```cpp
void TForm1::init645Interface(int Ver)
{
    cbDlt645Read->Clear();

    if (Ver == 2007) {
        // DLT645-2007版本（4字节数据标识符）
        cbDlt645Read->AddItem("当前正向有功总电能", (TObject*)0x00010000);
        cbDlt645Read->AddItem("当前正向有功总电能1象限", (TObject*)0x00010100);
        cbDlt645Read->AddItem("A相电压", (TObject*)0x02010100);
        // ... 更多项
    }
    else {
        // DLT645-1997版本（2字节数据标识符）
        cbDlt645Read->AddItem("当前正向有功总电能", (TObject*)0x9010);
        cbDlt645Read->AddItem("A相电压", (TObject*)0xB611);
        // ... 更多项
    }

    cbDlt645Read->ItemIndex = 0;
}
```

### 2. 设置电表地址
```cpp
void SetA(char *strA, char *A)
{
    uint64_t a;
    strA[12] = 0;  // 截断到12位
    sscanf(strA, "%I64X", &a);  // 16进制字符串转64位整数
    memcpy(A, (char*)&a, 6);   // 拷贝到6字节数组
}
```

### 3. 计算校验和
```cpp
unsigned char CS(unsigned char *str, int len)
{
    unsigned char s = 0;
    for (int i = 0; i < len; i++) {
        s += str[i];
    }
    return s;
}
```

### 4. 读取电表数据
```cpp
void __fastcall TForm1::btDlt645ReadClick(TObject *Sender)
{
    char buf[200];
    int Hsize = sizeof(DLT645_HEAD);
    int Tsize = sizeof(DLT645_TAIL);
    int DIsize = ck2007->Checked ? 4 : 2;  // 2007版4字节，1997版2字节

    DLT645_HEAD *pH = (DLT645_HEAD*)buf;
    unsigned char *pD = (unsigned char*)(buf + Hsize);
    DLT645_TAIL *pT = (DLT645_TAIL*)(buf + Hsize + DIsize);

    // 获取要读取的数据标识符
    unsigned int DI = (int)(cbDlt645Read->Items->Objects[cbDlt645Read->ItemIndex]);

    // === 构建DLT645数据包 ===
    pH->F0 = 0x68;                          // 起始符
    SetA(edAddr->Text.c_str(), pH->A);       // 设置电表地址
    pH->F1 = 0x68;                          // 起始符
    pH->C = ck2007->Checked ? 0x11 : 0x01;  // 控制码（读）
    pH->L = DIsize;                          // 数据域长度

    // 拷贝数据标识符并进行0x33加密
    memcpy(pD, &DI, DIsize);
    for (int i = 0; i < DIsize; i++) {
        pD[i] = pD[i] + 0x33;
    }

    // 计算校验码和设置结束符
    pT->CS = CS(buf, Hsize + DIsize);
    pT->F2 = 0x16;

    // === 发送到服务器（由服务器转发给电表设备）===
    MYINFO *ptinfo = (MYINFO*)(clbUsers->Items->Objects[clbUsers->ItemIndex]);
    SendCmd(g_sock, CMD_METER, g_myinfo.id, ptinfo->id,
            buf, Hsize + DIsize + Tsize, SERVER_IP, SERVER_PORT);
}
```

### 5. 解析DLT645回复
```cpp
// 在ProcessPkt函数中处理CMD_METER的回复
if (pH->cmd & 0x80) {  // 是回复
    unsigned char *pdat = buf + sizeof(PKTH);

    // 跳过FE字节（帧起始符）
    while (*pdat == 0xFE) pdat++;

    DLT645_HEAD *pH645 = (DLT645_HEAD*)pdat;
    unsigned char *pD645 = pdat + sizeof(DLT645_HEAD);

    // 数据解密（减去0x33）
    for (DWORD i = 0; i < pH645->L; i++) {
        pD645[i] = pD645[i] - 0x33;
    }

    if (ck2007->Checked) {  // 2007版本
        unsigned int DI = *((unsigned int*)pD645);
        pD645 += 4;

        if (DI == 0x00010000) {  // 电能
            sprintf(t, "结果 = %02X%02X%02X.%02X kWh   ",
                    pD645[3], pD645[2], pD645[1], pD645[0]);
        }
        else if (DI == 0x02010100) {  // A相电压
            sprintf(t, "A相电压 = %X%01X.%01X V   ",
                    pD645[1], pD645[0] >> 4, pD645[0] & 0x0F);
        }
    }
    else {  // 1997版本
        unsigned short DI = *((unsigned short*)pD645);
        pD645 += 2;

        if (DI == 0x9010) {  // 总电能
            sprintf(t, "总电能 = %02X%02X%02X.%02X kWh   ",
                    pD645[3], pD645[2], pD645[1], pD645[0]);
        }
        else if (DI == 0xB611) {  // A相电压
            sprintf(t, "A相电压 = %X%02X V    ",
                    pD645[1], pD645[0]);
        }
    }
}
```

---

## 🔌 串口通信

### 1. 打开/关闭串口
```cpp
void __fastcall TForm1::btOpenComClick(TObject *Sender)
{
    COMMTIMEOUTS TimeOuts;
    BYTE parity[3] = { NOPARITY, EVENPARITY, ODDPARITY };

    AnsiString comname = "\\\\.\\";  // 支持COM10以上的串口
    comname = comname + edComPort->Text;

    if (hCom == INVALID_HANDLE_VALUE) {
        // === 打开串口 ===
        hCom = CreateFile(comname.c_str(),
            GENERIC_READ | GENERIC_WRITE,  // 读写权限
            0,                              // 不共享
            NULL,
            OPEN_EXISTING,                  // 打开已存在的设备
            FILE_ATTRIBUTE_NORMAL,          // 同步I/O
            NULL);

        if (hCom == INVALID_HANDLE_VALUE) {
            mmComTest->Lines->Add("打开COM失败!\n");
            return;
        }

        mmComTest->Lines->Add("COM打开成功！\n");

        // 设置缓冲区大小
        SetupComm(hCom, 1024, 1024);

        // 设置超时
        TimeOuts.ReadIntervalTimeout = MAXDWORD;
        TimeOuts.ReadTotalTimeoutMultiplier = 0;
        TimeOuts.ReadTotalTimeoutConstant = 0;
        TimeOuts.WriteTotalTimeoutMultiplier = 1;
        TimeOuts.WriteTotalTimeoutConstant = 1;
        SetCommTimeouts(hCom, &TimeOuts);

        // 设置串口参数
        DCB dcb;
        GetCommState(hCom, &dcb);
        dcb.BaudRate = edComRate->Text.ToInt();  // 波特率
        dcb.ByteSize = 8;                         // 数据位
        dcb.Parity = parity[cbParity->ItemIndex]; // 校验位
        dcb.StopBits = ONESTOPBIT;                // 停止位
        SetCommState(hCom, &dcb);

        btOpenCom->Caption = "关闭串口";
        tmrReadCom->Enabled = true;
    }
    else {
        // === 关闭串口 ===
        tmrReadCom->Enabled = false;
        CloseHandle(hCom);
        hCom = INVALID_HANDLE_VALUE;
        btOpenCom->Caption = "打开串口";
        mmComTest->Lines->Add("COM关闭！\n");
    }
}
```

### 2. 串口接收处理
```cpp
void __fastcall TForm1::tmrReadComTimer(TObject *Sender)
{
    if (hCom == INVALID_HANDLE_VALUE) return;

    char rbuf[1000], showbuf[1000];
    unsigned long len;

    memset(rbuf, 0, 1000);
    bool res = ReadFile(hCom, rbuf, sizeof(rbuf), &len, NULL);

    if (!res) {
        mmComTest->Lines->Add("读串口失败!");
        return;
    }

    if (len > 0) {
        mmComTest->Lines->Add("串口接收：");
        if (cbHexShow->Checked) {
            // 十六进制显示
            int pos = 0;
            for (int i = 0; i < len; i++) {
                pos += sprintf(showbuf + pos, "%02X ", (unsigned char)(rbuf[i]));
            }
            mmComTest->Lines->Add(showbuf);
        }
        else {
            mmComTest->Lines->Add(rbuf);
        }
    }
}
```

### 3. 串口发送
```cpp
void __fastcall TForm1::btComSendClick(TObject *Sender)
{
    if (hCom == INVALID_HANDLE_VALUE) return;

    char buf[1000], showbuf[1000];
    unsigned long len, slen;

    strcpy(buf, edComSendBox->Text.c_str());
    len = strlen(buf);

    mmComTest->Lines->Add("串口发送:");

    if (cbHexSend->Checked) {
        // 十六进制发送
        len = Str2Hex(buf, buf, 1000);
        int pos = 0;
        for (int i = 0; i < len; i++) {
            pos += sprintf(showbuf + pos, "%02X ", (unsigned char)(buf[i]));
        }
        mmComTest->Lines->Add(showbuf);
    }
    else {
        mmComTest->Lines->Add(buf);
    }

    bool res = WriteFile(hCom, buf, len, &slen, NULL);
    if (!res || len != slen) {
        mmComTest->Lines->Add("发送失败");
    }
}
```

### 4. 字符串转十六进制
```cpp
int Str2Hex(char *str, char *buf, int bufsize)
{
    int v, i = 0;
    char *p = strtok(str, " ");

    if (!buf || !bufsize) return 0;

    while (p != NULL) {
        sscanf(p, "%x", &v);  // 16进制字符串转整数
        if (i < bufsize) {
            buf[i] = v;
            i++;
        }
        else {
            break;
        }
        p = strtok(NULL, " ");
    }
    return i;
}
```

---

## 🎨 用户界面结构

根据 `Unit1.dfm` 文件，界面结构如下：

```
Form1 (主窗体)
└── PageControl1 (页面控制器)
    ├── TabSheet1 (远程功能)
    │   ├── Panel2 (左侧面板)
    │   │   ├── Panel4 (登录面板)
    │   │   │   ├── btLogin (登录按钮)
    │   │   │   └── Button1 (设置按钮)
    │   │   └── Panel3 (用户列表)
    │   │       ├── clbUsers (在线用户列表)
    │   │       └── pnSetup (设置面板)
    │   └── PageControl2 (功能页面)
    │       ├── TabSheet3 (聊天)
    │       │   ├── mmMsg (消息显示框)
    │       │   └── Panel5 (发送面板)
    │       ├── TabSheet4 (抄表)
    │       │   ├── mmMeter (抄表日志)
    │       │   └── pnMeterPannel (抄表控制)
    │       └── TabSheet2 (ICM)
    │           ├── PaintBoxICM (ICM数据显示)
    │           └── Panel9 (ICM控制)
    └── tsCommOp (本地串口)
        ├── mmComTest (串口数据显示)
        └── Panel10 (串口控制)
```

---

## ⚙️ 定时器组件

| 定时器 | 间隔 | 用途 |
|--------|------|------|
| `tmrKeepLive` | 默认 | 发送保活命令（心跳） |
| `tmrReciever` | 10ms | 接收UDP数据 |
| `tmrReadCom` | 10ms | 读取串口数据 |
| `tmrICMSender` | 100ms | 发送ICM数据请求 |
| `tmrICMPlot` | 100ms | 绘制ICM数据图表 |

---

## 🔧 工具函数

### 1. 计算校验和（Checksum）
```cpp
void __fastcall TForm1::CS1Click(TObject *Sender)
{
    unsigned char buf[1000], CS = 0;
    int len = Str2Hex(edComSendBox->SelText.c_str(), buf, 1000);

    for (int i = 0; i < len; i++) {
        CS += buf[i];
    }

    sprintf(buf, "CS=0x%02X", CS);
    MessageBox(this->Handle, buf, "16进制校验和", 0);
}
```

### 2. 计算CRC16
```cpp
void __fastcall TForm1::CRC161Click(TObject *Sender)
{
    unsigned char buf[1000];
    unsigned int crc = 0xFFFF;
    int len = Str2Hex(edComSendBox->SelText.c_str(), buf, 1000);

    for (int pos = 0; pos < len; pos++) {
        crc ^= (unsigned int)buf[pos];
        for (int i = 8; i != 0; i--) {
            if ((crc & 0x0001) != 0) {
                crc >>= 1;
                crc ^= 0xA001;
            }
            else {
                crc >>= 1;
            }
        }
    }

    // 高低字节转换
    crc = ((crc & 0x00ff) << 8) | ((crc & 0xff00) >> 8);

    sprintf(buf, "crc=0x%04X", crc);
    MessageBox(this->Handle, buf, "16进制CRC16", 0);
}
```

---

## 📝 使用说明

### 基本操作流程

1. **启动UDP服务器**（如果需要）：双击登录面板
2. **配置网络**：点击"设置"按钮，输入服务器地址、端口、用户名、密码
3. **选择终端类型**：上位机用户 或 电表设备
4. **登录**：点击"登录"按钮
5. **选择目标用户**：在在线客户端列表中选择要通信的用户
6. **功能使用**：
   - **聊天**：在聊天页面发送文本消息
   - **抄表**：在抄表页面选择电表地址和要读取的数据项
   - **ICM**：在ICM页面连续读取传感器数据
   - **串口**：在本地串口页面测试串口通信

### 串口注意事项

根据 `createfile打开串口失败问题.txt` 文件：

> COM10及以上的串口需要使用 `\\\\.\\COM10` 格式来打开，这是微软的规范要求。

代码中已经正确处理了这个问题：
```cpp
AnsiString comname = "\\\\.\\";   // 支持COM10以上的串口
comname = comname + edComPort->Text;
```

---

## 🎯 总结

这个程序是一个**功能完善的智能电网电表抄收系统**，具有以下特点：

✅ **网络通信**：基于UDP的自定义协议，支持多用户通信
✅ **电表协议**：完整支持DLT645-1997/2007和Modbus-RTU
✅ **串口通信**：支持RS485电表连接，包含完整的串口调试功能
✅ **传感器支持**：支持ICM六轴传感器数据采集
✅ **数据转发**：上位机可以作为中继，转发电表操作请求到串口设备
✅ **工具函数**：提供校验和、CRC16计算工具

这个程序展示了完整的嵌入式通信系统开发流程，从网络协议设计到硬件接口实现，是学习智能电网通信的绝佳示例。
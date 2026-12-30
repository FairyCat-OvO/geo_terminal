# 地质勘探终端 geo_terminal

> 本 README 由 [`geo_terminal/地质勘探终端_源码说明.txt`](geo_terminal/地质勘探终端_源码说明.txt) 重新排版整理，便于在代码仓库中直接阅读。

<a id="project-overview"></a>
## 项目简介

- **主要功能**：地质勘探车辆准入、人员刷卡认证、舱门 / 箱锁舵机控制、蜂鸣报警、GPS 定位上报、离线轨迹回放、状态指示灯、光电门采集。
- **平台地址**：TCP `120.27.12.200:15343`。
- **终端信息**：终端号 `091111222212`，类型 `ACCESS`。
- **运行环境**：FS6818 开发板 + EC20 4G 模块，交叉编译、静态链接，运行于板子的 BusyBox Linux。
- **线程模型**：主线程负责命令行交互，另有 LED、RFID、GPS 采集上报、网络接收、光电门采集五个工作线程。

<a id="how-it-works"></a>
## 功能与运行原理

程序启动后，`main()` 先初始化状态、LED、舵机、蜂鸣器、光电门和网络，然后创建各个工作线程，最后进入串口命令循环。

核心调用关系可以概括为：

```text
RFID 线程读取队员卡 → g_card_uid
        ↓
主线程读取 3 位授权码 → auth_report_code()
        ↓
net_send_frame(0x0066) → TCP 平台
        ↓
平台返回 0x8816 → net_recv_thread() → msg_handle_feed()
        ↓
msg_handle_dispatch() → servo_open_door() / alarm / 状态标志
        ↓
g_report_now=1 → GPS 线程组织 0x0200 状态帧上报
```

硬件操作统一遵循 Linux“设备文件 + 驱动”的方式：应用层 `open()`、`read()`、`write()`、`ioctl()` 访问 `/dev` 下的设备节点，真正的 GPIO、PWM、串口和 RFID 时序由对应的 `.ko` 内核驱动完成。

<a id="directory-layout"></a>
## 目录说明

| 目录 / 文件 | 说明 |
| --- | --- |
| [`geo_terminal/`](geo_terminal/) | C 源码、`Makefile`、轨迹数据、驱动模块和编译上板说明 |
| [`app/`](app/) | 部署到开发板的运行目录，包含已编译的 ARM 程序 `geo_terminal`、`.ko` 驱动、轨迹文件和硬件测试工具 |
| [`geo_terminal/Makefile`](geo_terminal/Makefile) | 使用 `arm-none-linux-gnueabi-gcc` 交叉编译全部源码 |
| [`geo_terminal/geotrack_*.txt`](geo_terminal/) | 离线历史轨迹数据，可供 `uppath` 命令逐点回放 |
| [`geo_terminal/README-编译上板说明.md`](geo_terminal/README-编译上板说明.md) | 驱动加载、节点创建、4G 联网和上板运行步骤 |

<a id="status-bits"></a>
## 0x0200 状态位 / 报警位对照

| 位 | 含义 | 置位来源 |
| --- | --- | --- |
| bit1 | 已定位 | GPS 定位成功 |
| bit2 | 疲劳驾驶 / 野外超时 | `0x8818` 下行 / 自测菜单 |
| bit15 | 蜂鸣器报警 | `alarm_on()` |
| bit22 | 样品箱门（DOOR 告警） | 舱门或箱锁任一开启 |
| bit23 | 风扇 / 继电器 | `0x8812` 下行 |
| bit25 | 准入通过 | `0x8816` 应答通过 |
| bit26 | 仪器舱门 | 舵机开门 |
| bit27 | 岩芯箱锁 | 舵机解锁 / 光电门遮挡 |

<a id="message-ids"></a>
## 平台消息 ID

| 消息 ID | 含义 |
| --- | --- |
| `0x0066` | 终端主动上报准入信息（卡号 + 授权码） |
| `0x0200` | 终端上报位置 / 状态 / 报警 |
| `0x8816` | 准入认证应答 |
| `0x8817` | 解锁 / 落锁指令 |
| `0x8818` | 疲劳驾驶 / 野外超时 / 解除 |
| `0x8811` | 样品箱门报警 |
| `0x8812` | 风扇 / 继电器控制 |
| `0x8819` | 温度阈值设置 |

<a id="build"></a>
## Ubuntu 编译与部署

本工程使用 ARM Linux 交叉编译器，在 Ubuntu 虚拟机中执行：

```bash
cd geo_terminal
make clean && make
file geo_terminal                 # 确认 ARM EABI5、静态链接
sudo cp geo_terminal /source/rootfs/app/
sudo cp geotrack_*.txt /source/rootfs/app/
```

为什么通常在 Ubuntu 中编译：开发板是 ARM 架构，而日常电脑多为 x86/x64 架构。`arm-none-linux-gnueabi-gcc` 可以在 x86 Linux 主机上生成开发板可执行的 ARM ELF 文件；同时工程使用了 `pthread`、`termios`、Socket、`ioctl` 和 `/dev` 设备文件等 Linux 接口，在 Ubuntu 交叉编译环境中配置最直接。

上板运行前还需要加载驱动、配置 4G 网络和设备节点，完整步骤见 [`geo_terminal/README-编译上板说明.md`](geo_terminal/README-编译上板说明.md)。

<a id="source-details"></a>
## 源码章节详解

下面内容按原说明文档的 16 个章节整理，代码段默认折叠，可点击展开。

## 目录

- [项目简介](#project-overview)
- [功能与运行原理](#how-it-works)
- [目录说明](#directory-layout)
- [0x0200 状态位 / 报警位对照](#status-bits)
- [平台消息 ID](#message-ids)
- [Ubuntu 编译与部署](#build)
- [源码章节详解](#source-details)
  - [1. 全局状态变量 geo_state](#sec-1)
  - [2. 串口底层 gprs_file_handle / GPRS_uart_show](#sec-2)
  - [3. 网络收发 net.c](#sec-3)
  - [4. 准入授权 auth](#sec-4)
  - [5. RFID 刷卡 rfid](#sec-5)
  - [6. 舵机 servo](#sec-6)
  - [7. 蜂鸣报警 alarm](#sec-7)
  - [8. 下行报文解析 msg_handle](#sec-8)
  - [9. GPS 采集与上报线程 gps_handle.c](#sec-9)
  - [10. 定位帧组帧 gps_report.c](#sec-10)
  - [11. 离线轨迹 track](#sec-11)
  - [12. 状态指示灯 led](#sec-12)
  - [13. 光电门 photo](#sec-13)
  - [14. 底座遗留界面 menu_show.c](#sec-14)
  - [15. 主流程 main.c](#sec-15)
  - [16. 编译脚本 Makefile](#sec-16)


---

<a id="sec-1"></a>
## 1. 全局状态变量 geo_state

各线程共享的业务标志位，全部用 volatile 修饰，防止编译器优化掉多线程间的读写。准入结果、舱门、箱锁、蜂鸣报警、疲劳驾驶、风扇、菜单请求、上报请求、网络在线、GPS 定位、启动阶段都集中在这里定义，最终随 0x0200 报文上报到平台。


### 文件：[`geo_state.h`](geo_terminal/geo_state.h)

- extern 变量声明：各全局标志位的作用见代码注释

<details>
<summary>展开 / 收起完整代码</summary>

```c
#ifndef __GEO_STATE_H__
#define __GEO_STATE_H__

/*
 * 全局业务状态（各线程共享，0/1 语义见下）
 * 状态位/报警位最终随 0x0200 位置报警报文上报。
 */

/* 准入结果：0 未认证/失败，1 准入通过（0x8816 应答后置位） */
extern volatile int g_auth_ok;
/* 仪器舱门：0 关，1 开（舵机联动） */
extern volatile int g_door_open;
/* 岩芯箱锁：0 锁，1 开（舵机联动） */
extern volatile int g_lock_open;
/* 蜂鸣器报警：0 解除，1 报警（0x8818/0x8811 联动） */
extern volatile int g_alarm;
/* 疲劳驾驶：0 非疲劳，1 疲劳（0x8818=1 置位，报警标志 bit2） */
extern volatile int g_fatigue_drive;
/* 风扇/继电器：0 关，1 开（0x8812 联动，可选） */
extern volatile int g_fan_on;
/* 准入通过后请求主线程弹出手动舵机管理菜单：0 不请求，1 请求 */
extern volatile int g_servo_menu_request;
/* 状态/报警发生变化，请求 GPS 线程优先主动上报一帧 0x0200 */
extern volatile int g_report_now;

/* 网络是否已连上平台：1 在线，0 断线（net.c 维护） */
extern volatile int g_net_online;
/* GPS 是否已定位：1 定位成功，0 未定位（gps_handle.c 维护） */
extern volatile int g_gps_fixed;
/* 启动阶段：1 程序刚启动，指示灯走启动闪烁；联网后由 net 线程清 0 */
extern volatile int g_boot;

#endif /* __GEO_STATE_H__ */
```

</details>


### 文件：[`geo_state.c`](geo_terminal/geo_state.c)

- 变量定义：所有标志位初始为 0，g_boot 启动阶段初始为 1

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include "geo_state.h"

volatile int g_auth_ok  = 0;
volatile int g_door_open = 0;
volatile int g_lock_open = 0;
volatile int g_alarm    = 0;
volatile int g_fatigue_drive = 0;
volatile int g_fan_on   = 0;
volatile int g_servo_menu_request = 0;
volatile int g_report_now = 0;
volatile int g_net_online = 0;
volatile int g_gps_fixed  = 0;
volatile int g_boot       = 1;
```

</details>


---

<a id="sec-2"></a>
## 2. 串口底层 gprs_file_handle / GPRS_uart_show

打开 EC20 的两个串口：ttyUSB2 为 AT 口、ttyUSB1 为 GPS 口；按 115200、8 数据位、1 停止位、无校验配置 termios。另外提供在返回字符串里匹配 OK / ERR 的辅助函数。


### 文件：[`gprs_uart_show.h`](geo_terminal/gprs_uart_show.h)

- 公共头：AT/GPS 命令宏、外部变量与各模块函数声明

<details>
<summary>展开 / 收起完整代码</summary>

```c
#ifndef __H__
#define __H__
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>


#define LEN       24
#define N         128
#define DEBUG     0
//GPRS
#define TXT_MODE  "AT+CMGF=1\r"
#define CHI_MODE  "AT+CMGF=0\r"
#define SET_TE    "AT+CSCS=\"GSM\"\r"
#define HAND_UP   "AT+CHUP\r"
//GPS
#define GPS_START "AT+QGPS=1\r"
#define GPS_END   "AT+QGPSEND\r"


extern char phone_num[15];
extern char msg_content[256];

/*相关函数声明*/
extern int gprs_tty_usb_open(void);
extern int gps_tty_usb_open(void);
extern void tty_usb_close(int fd);
extern int baud_choose(int baud);
extern int tty_usb_set(int fd, int baud, int size, int stop);
extern int tty_usb_set_1(int fd);
extern int gprs_option_handle(int gprs_mode_num , int fd);
extern unsigned char uart_menu_show(void);
extern unsigned char gps_uart_menu_show(void);
extern int msg_menu_show(void);
extern char* phone_menu_show(char phone_num[12]);
extern int gprs_menu_show(void);
extern void gps_reset_menu_show(void);
extern int goodbye_menu_show(void);
extern void msg_send_success_show(void);
extern char* msg_content_show(char msg_content[256]);
extern int string_compare(char ch1[N]);
extern int string_compare_error(char ch1[N]);
extern void gps_data_show(char gps_data[512], int second);
extern int gps0_menu_show(void);

/* 网络层 */
extern int net_init(void);
extern int net_send_data(unsigned char *buf, int len);
/* 统一组包发送：消息ID + 消息体，内部完成头/BCD/流水号/转义/校验/发送 */
extern int net_send_frame(int instruction, int data_len, unsigned char *data);

/* GPS 采集线程 */
extern void *gps_thread(void *arg);
/* 平台下行报文接收线程 */
extern void *net_recv_thread(void *arg);

/* 位置报警上报（gps_report.c） */
extern int Position_Frame_Report(double Latitude, double Longitude, long UTC_Date, double UTC_Time);

#endif
```

</details>


### 文件：[`GPRS_uart_show.c`](geo_terminal/GPRS_uart_show.c)

- string_compare：在返回串里查找 OK
- string_compare_error：在返回串里查找 ERR

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include "gprs_uart_show.h"

/* 在返回串里查找 "OK" */
extern int string_compare(char ch1[N])
{
	char *p;
	p = ch1;
	while (*p != '\0')
	{
		if ((*p == 'O') && ((*(p + 1)) == 'K'))
		{
			return 1;
		}
		else
		{
			p++;
		}
	}
	return 0;
}

/* 在返回串里查找 "ERR" */
extern int string_compare_error(char ch1[N])
{
	char *p;
	p = ch1;
	while (*p != '\0')
	{
		if ((*p == 'E') && ((*(p + 1)) == 'R') && ((*(p + 2)) == 'R'))
		{
			return 1;
		}
		else
		{
			p++;
		}
	}
	return 0;
}
```

</details>


### 文件：[`gprs_file_handle.c`](geo_terminal/gprs_file_handle.c)

- gprs_tty_usb_open：打开 AT 口
- gps_tty_usb_open：打开 GPS 口
- tty_usb_close：关闭串口
- baud_choose：波特率到 termios 常量的映射
- tty_usb_set：按波特率/数据位/停止位配置串口
- tty_usb_set_1：另一套串口配置

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include "gprs_uart_show.h"



/*打开GPRS设备文件函数*/

extern int gprs_tty_usb_open(void)
{
	int fd;
	printf("# Opening ttyUSB2 ...\n");
	while((fd = open("/dev/ttyUSB2" , O_RDWR | O_NOCTTY )) == -1)
	{
		sleep(1);
		printf("open ttyUSB2 error: %s\n" , strerror(errno));
	}

	return fd;
}
/*打开GPS设备文件函数*/
extern int gps_tty_usb_open(void)
{
	int fd;
	printf("# Opening ttyUSB1 ...\n");
	while((fd = open("/dev/ttyUSB1" , O_RDWR | O_NOCTTY | O_NONBLOCK)) == -1)
	{
		sleep(1);
		printf("open ttyUSB1 error: %s\n" , strerror(errno));
	}
	return fd;
}

extern void tty_usb_close(int fd)
{
	close(fd);
}
#if 1
/*波特率选择函数*/
extern int baud_choose(int baud)
{
	int baudrates;

	switch(baud){
	case 0: baudrates = B0; break;
	case 9600: baudrates = B9600; break;
	case 19200: baudrates = B19200; break;
	case 38400: baudrates = B38400; break;
	case 57600: baudrates = B57600; break;
	case 115200: baudrates = B115200; break;
	default : baudrates = -1;
	}

	return baudrates;
}

/*设备文件串口属性设置函数*/
extern int tty_usb_set(int fd, int baud, int size, int stop)
{
	int baudrates;
	int csx;
	struct termios old_attr, new_attr;

	tcgetattr(fd, &old_attr);
	new_attr = old_attr;

	if(-1 == (baudrates = baud_choose(baud))){
		printf("no baudrates you wanted, default option: 115200\n");
		baudrates = B115200;
	}

	cfsetispeed(&new_attr , baudrates);  //设置串口的输入/输出波特率。一般情况下输入和输出波特率相等的
	cfsetospeed(&new_attr , baudrates);
	new_attr.c_cflag |= (CLOCAL | CREAD);

	switch(size){
	case 5: csx = CS5; break;
	case 6: csx = CS6; break;
	case 7: csx = CS7; break;
	default : csx = CS8; break;
	}

	new_attr.c_cflag &= ~CSIZE;
	new_attr.c_cflag |= csx;
	new_attr.c_cflag &= ~CSTOPB;
	new_attr.c_cflag &= ~PARENB;
	new_attr.c_cflag &= ~CRTSCTS;
	new_attr.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
	new_attr.c_iflag |= (IXON | IXOFF | IXANY);
	new_attr.c_oflag &= ~OPOST;
	//	new_attr.c_cc[VMIN]  = LEN;
	//	new_attr.c_cc[VTIME] = 200; //2s

	if( -1 == tcsetattr(fd , TCSANOW , &new_attr)){   //激活配置
		perror("set ttyusbx error");
		exit(EXIT_FAILURE);
	}
	return 0;
}
#endif


extern int tty_usb_set_1(int fd)
{
	int baudrates;
	int csx;
	struct termios opt;

	tcgetattr(fd, &opt);
	cfsetispeed(&opt, B115200);
	cfsetospeed(&opt, B115200);

	opt.c_cflag |= (CLOCAL | CREAD);

	opt.c_cflag &= ~CSIZE;
	opt.c_cflag &= ~CRTSCTS;
	opt.c_cflag |= CS8;

	opt.c_iflag |= IGNPAR;
	opt.c_cflag &= ~CSTOPB;

	opt.c_oflag = 0;
	opt.c_lflag = 0;

	tcsetattr(fd, TCSANOW, &opt);

	return 0;

}
```

</details>


---

<a id="sec-3"></a>
## 3. 网络收发 net.c

负责与平台 TCP 长连接：连接 120.27.12.200:15343，断线后自动重连；发送走 send，接收线程循环 recv，把收到的字节流交给 msg_handle 组帧解析。


### 文件：[`net.c`](geo_terminal/net.c)

- net_init：连接平台，成功置 g_net_online、清 g_boot
- net_send_data：发送一帧，失败重连
- net_recv_thread：接收线程，recv 后喂给 msg_handle_feed

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <string.h>
#include <errno.h>
#include "gprs_uart_show.h"
#include "msg_handle.h"
#include "geo_state.h"

/* 平台上报服务器 */
#define SERVER_IP    "120.27.12.200"
#define SERVER_PORT  15343

static int g_sock = -1;

/* 连接平台，成功返回 0，失败返回 -1 */
int net_init(void)
{
    struct sockaddr_in servaddr;

    if (g_sock != -1)
        return 0;

    g_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (g_sock == -1) {
        perror("socket");
        return -1;
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(SERVER_PORT);
    servaddr.sin_addr.s_addr = inet_addr(SERVER_IP);

    if (connect(g_sock, (struct sockaddr *)&servaddr, sizeof(servaddr)) == -1) {
        perror("connect");
        close(g_sock);
        g_sock = -1;
        g_net_online = 0;
        return -1;
    }

    g_net_online = 1;
    g_boot = 0;   /* 联网成功，退出启动灯效阶段 */
    printf("net connect %s:%d ok\n", SERVER_IP, SERVER_PORT);
    return 0;
}

/* 发送一帧上报数据，成功返回发送字节数，失败返回 -1 */
int net_send_data(unsigned char *buf, int len)
{
    int n;

    if (g_sock == -1) {
        if (net_init() == -1)
            return -1;
    }

    n = send(g_sock, buf, len, 0);
    if (n == -1) {
        perror("send");
        close(g_sock);
        g_sock = -1;
        return -1;
    }
    return n;
}

/* 平台下行报文接收线程：阻塞 recv，喂给协议解析分发 */
void *net_recv_thread(void *arg)
{
    unsigned char buf[1024];
    int n;

    (void)arg;

    while (1) {
        if (g_sock == -1) {
            if (net_init() == -1) {
                sleep(2);
                continue;
            }
        }

        n = recv(g_sock, buf, sizeof(buf), 0);
        if (n <= 0) {
            printf("[NET] 连接断开，准备重连\n");
            close(g_sock);
            g_sock = -1;
            g_net_online = 0;
            sleep(2);
            continue;
        }

        msg_handle_feed(buf, n);
    }

    return NULL;
}
```

</details>


---

<a id="sec-4"></a>
## 4. 准入授权 auth

队员卡读到后，把 4 字节卡号和用户输入的 3 位授权码拼成 0x0066 报文上报平台。授权码不在串口明文回显，只提示已录入；准入结果由 0x8816 下行应答置位 g_auth_ok。


### 文件：[`auth.h`](geo_terminal/auth.h)

- auth_init：状态清零
- auth_input_code_and_report：读 3 位授权码后上报
- auth_card_valid：是否已读到有效队员卡
- auth_report_code：用已读入的一行文本组 0x0066 上报

<details>
<summary>展开 / 收起完整代码</summary>

```c
#ifndef __AUTH_H__
#define __AUTH_H__

extern unsigned char g_card_uid[4];
extern unsigned char g_auth_code[3];

void auth_init(void);
/* 串口交互：提示并读取 3 位授权码后上报 0x0066 */
int auth_input_code_and_report(void);
/* 是否已读到有效队员卡 */
int auth_card_valid(void);
/* 用已读入的一行文本作为授权码，组 0x0066 上报 */
int auth_report_code(const char *line);

#endif
```

</details>


### 文件：[`auth.c`](geo_terminal/auth.c)

- auth_init：清零卡号/授权码/g_auth_ok
- auth_card_valid：4 字节卡号不全为 0 即有效
- auth_report_code：卡号 4 字节 + 授权码 3 字节组帧上报，不明文回显
- auth_input_code_and_report：跳过空行，读到非空授权码后上报

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "gprs_uart_show.h"
#include "geo_state.h"
#include "auth.h"

unsigned char g_card_uid[4] = {0, 0, 0, 0};
unsigned char g_auth_code[3]  = {0, 0, 0};

#define AUTH_BODY_LEN 7

void auth_init(void)
{
    memset(g_card_uid, 0, sizeof(g_card_uid));
    memset(g_auth_code, 0, sizeof(g_auth_code));
    g_auth_ok = 0;
}

int auth_card_valid(void)
{
    int i;
    for (i = 0; i < 4; i++)
        if (g_card_uid[i] != 0)
            return 1;
    return 0;
}

int auth_report_code(const char *line)
{
    unsigned char body[AUTH_BODY_LEN];
    int i;

    memset(g_auth_code, 0, sizeof(g_auth_code));
    for (i = 0; i < 3; i++)
        g_auth_code[i] = (i < (int)strlen(line)) ? (unsigned char)line[i] : 0x00;

    memcpy(&body[0], g_card_uid, 4);
    memcpy(&body[4], g_auth_code, 3);

    /* 不在串口明文回显授权码，避免旁边人看到；只提示已录入 */
    printf("[AUTH] 卡号: %02X %02X %02X %02X  授权码: ***\n",
           g_card_uid[0], g_card_uid[1], g_card_uid[2], g_card_uid[3]);

    return net_send_frame(0x0066, AUTH_BODY_LEN, body);
}

int auth_input_code_and_report(void)
{
    char line[16] = {0};
    int len, i;

    if (!auth_card_valid()) {
        printf("[AUTH] 未读到队员卡，请先刷卡\n");
        return -1;
    }

    /* 跳过残留回车/空行，直到读到非空授权码，避免把空码当成有效输入上报 */
    while (1) {
        printf("请输入3位授权码: ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("[AUTH] 读取授权码失败\n");
            return -1;
        }
        len = strlen(line);
        for (i = 0; i < len; i++) {
            if (line[i] == '\n' || line[i] == '\r') {
                line[i] = '\0';
                break;
            }
        }
        if (line[0] != '\0')
            break;
        printf("[AUTH] 授权码为空，请重新输入\n");
    }

    return auth_report_code(line);
}
```

</details>


---

<a id="sec-5"></a>
## 5. RFID 刷卡 rfid

读取 /dev/rfid_module0 上的 4 字节卡号；连续两次读到相同卡号才认定稳定，避免读到半截卡号。读到的卡号写入 g_card_uid，供准入上报使用。


### 文件：[`rfid.h`](geo_terminal/rfid.h)

- RFID_DEV：设备节点 /dev/rfid_module0
- rfid_open：打开设备
- rfid_read_card：读一次 4 字节卡号
- rfid_thread：刷卡线程入口

<details>
<summary>展开 / 收起完整代码</summary>

```c
#ifndef __RFID_H__
#define __RFID_H__

#define RFID_DEV "/dev/rfid_module0"

void *rfid_thread(void *arg);
int rfid_open(void);
int rfid_read_card(unsigned char *uid);

#endif
```

</details>


### 文件：[`rfid.c`](geo_terminal/rfid.c)

- rfid_open：打开设备节点
- rfid_read_card：read 4 字节，全 0 视为无效
- rfid_thread：连续两次相同才采信，新卡号写入 g_card_uid

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include "auth.h"
#include "rfid.h"

static int rfid_fd = -1;

static int uid_is_zero(const unsigned char *uid)
{
    int i;
    for (i = 0; i < 4; i++)
        if (uid[i] != 0)
            return 0;
    return 1;
}

int rfid_open(void)
{
    rfid_fd = open(RFID_DEV, O_RDWR);
    if (rfid_fd < 0) {
        printf("[RFID] open %s error: %s\n", RFID_DEV, strerror(errno));
        return -1;
    }
    return rfid_fd;
}

int rfid_read_card(unsigned char *uid)
{
    int n;
    unsigned char tmp[4] = {0};

    if (rfid_fd < 0)
        return -1;

    n = read(rfid_fd, tmp, 4);
    if (n != 4)
        return -1;
    if (uid_is_zero(tmp))
        return -1;

    memcpy(uid, tmp, 4);
    return 4;
}

void *rfid_thread(void *arg)
{
    unsigned char cur[4] = {0};
    unsigned char prev[4] = {0};
    unsigned char last[4] = {0, 0, 0, 0};
    int got_prev = 0;

    (void)arg;

    if (rfid_open() < 0) {
        printf("[RFID] 设备打开失败，线程退出\n");
        return NULL;
    }

    while (1) {
        memset(cur, 0, sizeof(cur));
        if (rfid_read_card(cur) == 4) {
            /* 连续两次读到相同卡号才认定稳定，避免读到半截卡号 */
            if (got_prev && !memcmp(cur, prev, 4)) {
                if (memcmp(cur, last, 4) != 0) {
                    memcpy(last, cur, 4);
                    memcpy(g_card_uid, cur, 4);
                    printf("[RFID] 读到队员卡: %02X %02X %02X %02X\n",
                           cur[0], cur[1], cur[2], cur[3]);
                }
            }
            memcpy(prev, cur, 4);
            got_prev = 1;
        } else {
            got_prev = 0;
        }
        usleep(100 * 1000);
    }

    close(rfid_fd);
    rfid_fd = -1;
    return NULL;
}
```

</details>


---

<a id="sec-6"></a>
## 6. 舵机 servo

通过 ioctl 驱动板载舵机（/dev/my_servo，魔术字 'S'，SET_ANGLE=_IO('S',5)，角度 0~180）。区分仪器舱门和岩芯箱锁两路状态：动作时更新对应全局标志并置 g_report_now 请求主动上报。串口手动菜单支持开门/关门/解锁/落锁，escape 返回。


### 文件：[`servo.h`](geo_terminal/servo.h)

- servo_open：打开舵机设备
- servo_open_door / servo_close_door：舱门开/关
- servo_open_lock / servo_lock：箱锁解锁/落锁
- servo_manual_menu：串口手动舵机菜单

<details>
<summary>展开 / 收起完整代码</summary>

```c
#ifndef __SERVO_H__
#define __SERVO_H__

/*
 * 舵机模块（仪器舱门 / 岩芯箱锁）
 * 节点 /dev/my_servo，ioctl 魔术字 'S'，SET_ANGLE = _IO('S',5)，角度 0~180。
 * 拨码 D6 ON，GPIO GPIOC7。
 */

/* 打开舵机设备，成功返回 0，失败 -1 */
int servo_open(void);

/* 仪器舱门：开 / 关 */
void servo_open_door(void);
void servo_close_door(void);

/* 岩芯箱锁：解锁 / 落锁 */
void servo_open_lock(void);
void servo_lock(void);

/* 串口手动舵机管理菜单：1=开门 0=关门 Esc=返回 */
void servo_manual_menu(void);

#endif /* __SERVO_H__ */
```

</details>


### 文件：[`servo.c`](geo_terminal/servo.c)

- servo_open：打开 /dev/my_servo
- servo_set_angle：限幅 0~180 后 ioctl 设角度
- servo_open_door / servo_close_door：更新舱门状态并请求上报
- servo_open_lock / servo_lock：更新箱锁状态并请求上报
- servo_manual_menu：1 开门 / 0 关门 / u 解锁 / l 落锁 / escape 返回

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <string.h>
#include "servo.h"
#include "geo_state.h"

#define SERVO_DEV   "/dev/my_servo"
#define IOCTL_MAGIC 'S'
#define SET_ANGLE   _IO(IOCTL_MAGIC, 5)

/* 角度行程（按实际舵机行程可调）：关 0°，开 90° */
#define ANGLE_CLOSE 0
#define ANGLE_OPEN  90

static int servo_fd = -1;

int servo_open(void)
{
    servo_fd = open(SERVO_DEV, O_RDWR);
    if (servo_fd < 0) {
        printf("[SERVO] open %s error: %s\n", SERVO_DEV, strerror(errno));
        return -1;
    }
    return 0;
}

static int servo_set_angle(int angle)
{
    if (servo_fd < 0)
        return -1;
    if (angle < 0)  angle = 0;
    if (angle > 180) angle = 180;
    ioctl(servo_fd, SET_ANGLE, angle);
    return 0;
}

void servo_open_door(void)
{
    g_door_open = 1;
    g_report_now = 1;
    servo_set_angle(ANGLE_OPEN);
    printf("[SERVO] 仪器舱门开启 (%d°)  door=%d lock=%d\n", ANGLE_OPEN, g_door_open, g_lock_open);
}

void servo_close_door(void)
{
    g_door_open = 0;
    g_report_now = 1;
    servo_set_angle(ANGLE_CLOSE);
    printf("[SERVO] 仪器舱门关闭 (%d°)  door=%d lock=%d\n", ANGLE_CLOSE, g_door_open, g_lock_open);
}

void servo_open_lock(void)
{
    g_lock_open = 1;
    g_report_now = 1;
    servo_set_angle(ANGLE_OPEN);
    printf("[SERVO] 岩芯箱锁解锁 (%d°)  door=%d lock=%d\n", ANGLE_OPEN, g_door_open, g_lock_open);
}

void servo_lock(void)
{
    g_lock_open = 0;
    g_report_now = 1;
    servo_set_angle(ANGLE_CLOSE);
    printf("[SERVO] 岩芯箱落锁 (%d°)  door=%d lock=%d\n", ANGLE_CLOSE, g_door_open, g_lock_open);
}

void servo_manual_menu(void)
{
    char line[16] = {0};
    char low[16] = {0};
    int i;

    printf("\n是否进入舵机管理 y/n: ");
    fflush(stdout);
    if (fgets(line, sizeof(line), stdin) == NULL)
        return;
    if (line[0] != 'y' && line[0] != 'Y') {
        printf("\n");
        return;
    }

    printf("\n舵机管理：1=开门 0=关门  u=解锁  l=落锁  escape=返回\n");
    while (1) {
        printf("舵机指令> ");
        fflush(stdout);
        memset(line, 0, sizeof(line));
        if (fgets(line, sizeof(line), stdin) == NULL)
            break;

        /* 去掉结尾换行/回车 */
        for (i = 0; line[i] != '\0'; i++) {
            if (line[i] == '\n' || line[i] == '\r') {
                line[i] = '\0';
                break;
            }
        }

        if (strcmp(line, "1") == 0) {
            servo_open_door();
        } else if (strcmp(line, "0") == 0) {
            servo_close_door();
        } else if (strcmp(line, "u") == 0 || strcmp(line, "U") == 0) {
            servo_open_lock();
        } else if (strcmp(line, "l") == 0 || strcmp(line, "L") == 0) {
            servo_lock();
        } else {
            /* 转小写后识别 escape 返回（大小写不敏感） */
            for (i = 0; line[i] != '\0' && i < 15; i++)
                low[i] = (line[i] >= 'A' && line[i] <= 'Z') ? line[i] + 32 : line[i];
            low[i] = '\0';
            if (strcmp(low, "escape") == 0)
                break;
            printf("未知指令：1=开门 0=关门 u=解锁 l=落锁 escape=返回\n");
        }
    }

    printf("\n已退出舵机管理\n");
}
```

</details>


---

<a id="sec-7"></a>
## 7. 蜂鸣报警 alarm

通过 /dev/pwm 控制蜂鸣器：使能、停止、设周期。疲劳驾驶、野外超时分别置对应报警位并开蜂鸣；自测菜单可在串口本地触发疲劳/超时/解除。蜂鸣状态 g_alarm、疲劳位 g_fatigue_drive 随 0x0200 上报。


### 文件：[`alarm.h`](geo_terminal/alarm.h)

- alarm_open：打开蜂鸣器设备
- alarm_on / alarm_off：持续报警 / 解除
- alarm_beep_once：短鸣一声
- alarm_trigger_fatigue：疲劳驾驶
- alarm_trigger_timeout：野外超时
- alarm_manual_menu：本地报警自测菜单

<details>
<summary>展开 / 收起完整代码</summary>

```c
#ifndef __ALARM_H__
#define __ALARM_H__

/*
 * 蜂鸣器报警模块
 * 节点 /dev/pwm，驱动 fs6818_pwm.ko，ioctl 魔术字 'K'：
 *   使能     _IO('K',0)
 *   停止     _IO('K',1)
 *   设周期   _IOW('K',3, int)
 */

/* 打开蜂鸣器设备，成功返回 0，失败 -1 */
int alarm_open(void);

/* 持续报警 / 解除报警 */
void alarm_on(void);
void alarm_off(void);

/* 短鸣一声（认证失败提示等） */
void alarm_beep_once(void);

/* 0x8818 三态动作（网络下行与串口自测共用同一套联动） */
/* 疲劳驾驶：置疲劳位 bit2 + 蜂鸣器 bit15 */
void alarm_trigger_fatigue(void);
/* 野外超时作业：蜂鸣器 bit15（疲劳位 bit2 不置） */
void alarm_trigger_timeout(void);

/* 串口本地报警自测菜单：1=疲劳驾驶 2=野外超时 0=解除 escape=返回 */
void alarm_manual_menu(void);

#endif /* __ALARM_H__ */
```

</details>


### 文件：[`alarm.c`](geo_terminal/alarm.c)

- alarm_open：打开 /dev/pwm，打开后先静默
- alarm_on：置 g_alarm，使能蜂鸣并设周期
- alarm_off：清 g_alarm，停止蜂鸣
- alarm_beep_once：开 300ms 再关
- alarm_trigger_fatigue：置疲劳位 + 蜂鸣
- alarm_trigger_timeout：超时置位 + 蜂鸣
- alarm_manual_menu：1 疲劳 / 2 超时 / 0 解除 / escape 返回

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <string.h>
#include "alarm.h"
#include "geo_state.h"

#define BEEP_DEV    "/dev/pwm"
#define BEEP_MAGIC  'K'
#define BEEP_ENABLE     _IO(BEEP_MAGIC, 0)
#define BEEP_STOP       _IO(BEEP_MAGIC, 1)
#define BEEP_SET_PERIOD _IOW(BEEP_MAGIC, 3, int)

/* 蜂鸣器周期取值（参考 pwm_music 音符周期 112~267，取中间值；上板可按音色微调） */
#define BEEP_PERIOD 150

static int beep_fd = -1;

int alarm_open(void)
{
    beep_fd = open(BEEP_DEV, O_RDWR);
    if (beep_fd < 0) {
        printf("[ALARM] open %s error: %s\n", BEEP_DEV, strerror(errno));
        return -1;
    }
    /* 打开后先静默，避免驱动/上次残留状态让蜂鸣器常驻响 */
    ioctl(beep_fd, BEEP_STOP);
    return 0;
}

void alarm_on(void)
{
    int period = BEEP_PERIOD;
    g_alarm = 1;
    g_report_now = 1;
    if (beep_fd < 0)
        return;
    ioctl(beep_fd, BEEP_ENABLE);
    ioctl(beep_fd, BEEP_SET_PERIOD, &period);
    printf("[ALARM] 蜂鸣器报警开启\n");
}

void alarm_off(void)
{
    g_alarm = 0;
    g_report_now = 1;
    if (beep_fd < 0)
        return;
    ioctl(beep_fd, BEEP_STOP);
    printf("[ALARM] 蜂鸣器报警解除\n");
}

void alarm_beep_once(void)
{
    if (beep_fd < 0)
        return;
    alarm_on();
    usleep(300 * 1000);
    alarm_off();
}

void alarm_trigger_fatigue(void)
{
    g_fatigue_drive = 1;
    alarm_on();
    printf("[ALARM] 疲劳驾驶报警（bit2 疲劳 + bit15 蜂鸣器）\n");
}

void alarm_trigger_timeout(void)
{
    /* 后台“疲劳/超时”告警单按 bit2 判定；超时同样置 bit2，随 bit15 蜂鸣一起上报 */
    g_fatigue_drive = 1;
    alarm_on();
    printf("[ALARM] 野外超时作业报警（bit2 疲劳/超时 + bit15 蜂鸣器）\n");
}

void alarm_manual_menu(void)
{
    char line[16] = {0};
    char low[16] = {0};
    int i;

    printf("\n报警自测：1=疲劳驾驶  2=野外超时作业  0=解除报警  escape=返回\n");
    while (1) {
        printf("报警指令> ");
        fflush(stdout);
        memset(line, 0, sizeof(line));
        if (fgets(line, sizeof(line), stdin) == NULL)
            break;

        /* 去掉结尾换行/回车 */
        for (i = 0; line[i] != '\0'; i++) {
            if (line[i] == '\n' || line[i] == '\r') {
                line[i] = '\0';
                break;
            }
        }

        if (strcmp(line, "1") == 0) {
            alarm_trigger_fatigue();
        } else if (strcmp(line, "2") == 0) {
            alarm_trigger_timeout();
        } else if (strcmp(line, "0") == 0) {
            g_fatigue_drive = 0;
            alarm_off();
        } else {
            /* 转小写后识别 escape 返回（大小写不敏感） */
            for (i = 0; line[i] != '\0' && i < 15; i++)
                low[i] = (line[i] >= 'A' && line[i] <= 'Z') ? line[i] + 32 : line[i];
            low[i] = '\0';
            if (strcmp(low, "escape") == 0)
                break;
            printf("未知指令：1=疲劳驾驶 2=野外超时 0=解除 escape=返回\n");
        }
    }

    printf("\n已退出报警自测\n");
}
```

</details>


---

<a id="sec-8"></a>
## 8. 下行报文解析 msg_handle

把 TCP 收到的字节流先攒包：按 7E 帧头帧尾切帧、还原 7D 转义、做异或校验，再按消息 ID 分发。已处理：0x8816 准入应答、0x8817 解锁/落锁、0x8818 疲劳/超时、0x8811 样品箱门报警、0x8812 风扇、0x8819 温度阈值、0x8001 通用应答。


### 文件：[`msg_handle.h`](geo_terminal/msg_handle.h)

- msg_handle_feed：喂入一段收到的报文字节

<details>
<summary>展开 / 收起完整代码</summary>

```c
#ifndef __MSG_HANDLE_H__
#define __MSG_HANDLE_H__

/*
 * 平台下行报文处理：接收线程把 TCP 收到的字节流喂进来，
 * 这里完成组帧、转义还原、校验、分发到舵机/蜂鸣器/准入状态。
 */

/* 喂入一段收到的报文字节 */
void msg_handle_feed(unsigned char *data, int len);

#endif /* __MSG_HANDLE_H__ */
```

</details>


### 文件：[`msg_handle.c`](geo_terminal/msg_handle.c)

- reply_ack：回复平台通用应答
- reply_temp_threshold：温度阈值应答
- auth_granted：判定准入应答结果是否通过
- dispatch_action：按消息 ID 执行舵机/蜂鸣/风扇等动作
- calc_xor：计算异或校验
- dump_hex：原始十六进制打印（调试用）
- msg_handle_dispatch：一帧数据解析后分发
- msg_handle_feed：字节流入口，攒包/转义/校验后分帧

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <stdio.h>
#include <string.h>
#include "gprs_uart_show.h"
#include "geo_state.h"
#include "msg_handle.h"
#include "auth.h"
#include "servo.h"
#include "alarm.h"

/* 组帧缓冲：TCP 流可能拆分一包，先攒包再解析 */
static unsigned char rx_buf[2048];
static int rx_len = 0;

/* 0x0001 通用应答：应答流水号 WORD + 应答ID WORD + 结果 BYTE */
static void reply_ack(unsigned int seq, unsigned int ack_id, unsigned char result)
{
    unsigned char body[5];
    body[0] = (seq >> 8) & 0xff;
    body[1] =  seq       & 0xff;
    body[2] = (ack_id >> 8) & 0xff;
    body[3] =  ack_id       & 0xff;
    body[4] = result;
    net_send_frame(0x0001, 5, body);
}

/* 0x0019 温度阈值应答：流水号 + 应答ID + 结果 + 上限 WORD + 下限 WORD */
static void reply_temp_threshold(unsigned int seq, unsigned int upper, unsigned int lower)
{
    unsigned char body[9];
    body[0] = (seq >> 8) & 0xff;
    body[1] =  seq       & 0xff;
    body[2] = 0x88;
    body[3] = 0x19;
    body[4] = 0x00;
    body[5] = (upper >> 8) & 0xff;
    body[6] =  upper       & 0xff;
    body[7] = (lower >> 8) & 0xff;
    body[8] =  lower       & 0xff;
    net_send_frame(0x0019, 9, body);
}

/*
 * 判断准入应答状态字节是否为“通过”。
 * 本平台 0x8816 的状态字节：标准写法成功=1；实测该平台把结果放在高半字节
 * （通过样本落在 0x10~0x1F，失败样本落在 0x00~0x0F），低半字节为流水/校验噪声。
 * 这里两种编码都兼容：等于 1 视为通过，高半字节非 0 也视为通过。
 */
static int auth_granted(unsigned char st)
{
    return (st == 1) || ((st & 0xF0) != 0);
}

/* 按消息 ID 执行业务动作，body 指向消息体首字节 */
static void dispatch_action(unsigned int msg_id, unsigned int seq,
                            unsigned char *body, int body_len)
{
    switch (msg_id) {
    case 0x8816: /* 准入认证应答：通过 -> 开门；失败 -> 短鸣提示 */
        if (auth_granted(body[0])) {
            g_auth_ok = 1;
            alarm_off();
            servo_open_door();
            g_servo_menu_request = 1;   /* 请主线程弹出手动舵机管理菜单 */
            printf("[MSG] 准入认证通过，仪器舱门已开（状态字节=0x%02X）\n", body[0]);
        } else {
            g_auth_ok = 0;
            alarm_beep_once();
            printf("[MSG] 准入认证失败（状态字节=0x%02X）\n", body[0]);
        }
        reply_ack(seq, msg_id, 0x00);
        break;

    case 0x8817: /* 解锁/锁车：1 解锁 / 0 落锁 */
        if (body[0] == 1)
            servo_open_lock();
        else
            servo_lock();
        reply_ack(seq, msg_id, 0x00);
        break;

    case 0x8818: /* 疲劳/超时：0 解除 / 1 疲劳驾驶 / 2 野外超时作业 */
        if (body[0] == 0) {
            g_fatigue_drive = 0;
            alarm_off();
            printf("[MSG] 疲劳/超时状态解除\n");
        } else if (body[0] == 1) {
            alarm_trigger_fatigue();
        } else { /* 2 野外超时作业 */
            alarm_trigger_timeout();
        }
        reply_ack(seq, msg_id, 0x00);
        break;

    case 0x8811: /* 样品箱门报警：1 报警 / 0 解除 */
        if (body[0] == 1)
            alarm_on();
        else
            alarm_off();
        reply_ack(seq, msg_id, 0x00);
        break;

    case 0x8812: /* 风扇/继电器：1 开 / 0 关（可选） */
        g_fan_on = body[0];
        g_report_now = 1;   /* 状态变更后主动上报一帧 0x0200 */
        printf("[MSG] 风扇/继电器: %s\n", g_fan_on ? "开" : "关");
        reply_ack(seq, msg_id, 0x00);
        break;

    case 0x8819: /* 温度阈值设置：上限 WORD + 下限 WORD，回 0x0019 */
        if (body_len >= 4) {
            unsigned int upper = (body[0] << 8) | body[1];
            unsigned int lower = (body[2] << 8) | body[3];
            printf("[MSG] 温度阈值: 上限=%d 下限=%d\n", upper, lower);
            reply_temp_threshold(seq, upper, lower);
        }
        break;

    case 0x8001: /* 平台通用应答，仅记录 */
        if (body_len >= 5)
            printf("[MSG] 平台通用应答: 应答ID=0x%02X%02X 结果=%d\n",
                   body[2], body[3], body[4]);
        break;

    default:
        printf("[MSG] 未处理消息 0x%04X\n", msg_id);
        break;
    }
}

/* 计算从 f[0] 到 f[off+body_len-1] 的异或校验 */
static unsigned char calc_xor(unsigned char *f, int off, int body_len)
{
    unsigned char xor = 0;
    int i;
    for (i = 0; i < off + body_len; i++)
        xor ^= f[i];
    return xor;
}

static void dump_hex(const char *tag, unsigned char *f, int flen)
{
    int i;
    printf("[MSG] %s 帧长=%d hex: ", tag, flen);
    for (i = 0; i < flen; i++)
        printf("%02X ", f[i]);
    printf("\n");
}

/* 解析一帧：依次尝试头偏移 22（带封装项）、18（不带封装项），校验通过才分发 */
static void msg_handle_dispatch(unsigned char *f, int flen)
{
    unsigned int msg_id, attr, body_len, seq;
    static const int offsets[2] = {22, 18};
    int k, off;
    unsigned char body[64];
    int ok = 0;

    if (flen < 19) {
        printf("[MSG] 报文过短: %d 字节\n", flen);
        return;
    }

    msg_id   = (f[0] << 8) | f[1];
    attr     = (f[2] << 8) | f[3];
    body_len = attr & 0x03ff;
    seq      = (f[16] << 8) | f[17];

    dump_hex("原始", f, flen);
    printf("[MSG] 消息ID=0x%04X 属性=0x%04X 体长=%d 流水号=%d\n",
           msg_id, attr, body_len, seq);

    /*
     * 0x8816 准入应答：平台未下发有效异或校验、体长也偏短，
     * 不再走偏移/校验流程，直接取最后一字节作为准入状态字节分发。
     */
    if (msg_id == 0x8816) {
        body[0] = f[flen - 1];
        dispatch_action(msg_id, seq, body, 1);
        return;
    }

    for (k = 0; k < 2; k++) {
        off = offsets[k];
        if (off + (int)body_len + 1 > flen) {
            continue;
        }
        if (calc_xor(f, off, body_len) != f[off + body_len]) {
            continue;
        }
        memcpy(body, &f[off], body_len);
        dispatch_action(msg_id, seq, body, body_len);
        ok = 1;
        break;
    }

    /* 兜底：校验/长度都不过时，短应答类消息仍按候选偏移取结果字节，避免动作完全丢失 */
    if (!ok && body_len >= 1 && flen >= 19) {
        for (k = 0; k < 2 && !ok; k++) {
            off = offsets[k];
            if (off < flen) {
                body[0] = f[off];
                dispatch_action(msg_id, seq, body, 1);
                ok = 1;
            }
        }
    }
}

void msg_handle_feed(unsigned char *data, int len)
{
    int i, head = -1, tail = -1, k;
    unsigned char frame[1024];
    int flen = 0;

    if (rx_len + len > (int)sizeof(rx_buf)) {
        printf("[MSG] 接收缓冲溢出，清空重攒\n");
        rx_len = 0;
    }
    memcpy(rx_buf + rx_len, data, len);
    rx_len += len;

    while (1) {
        head = -1;
        tail = -1;
        flen = 0;

        /* 找帧头 7E */
        for (i = 0; i < rx_len; i++) {
            if (rx_buf[i] == 0x7e) { head = i; break; }
        }
        if (head < 0) { rx_len = 0; return; }

        /* 找帧尾 7E */
        for (k = head + 1; k < rx_len; k++) {
            if (rx_buf[k] == 0x7e) { tail = k; break; }
        }
        if (tail < 0) break; /* 半包，等后续字节 */

        /* 去头尾、还原转义：7D 02→7E，7D 01→7D */
        for (k = head + 1; k < tail; k++) {
            if (rx_buf[k] == 0x7d && k + 1 < tail) {
                if (rx_buf[k + 1] == 0x02)
                    frame[flen++] = 0x7e;
                else if (rx_buf[k + 1] == 0x01)
                    frame[flen++] = 0x7d;
                else
                    frame[flen++] = rx_buf[k];
                k++;
            } else {
                frame[flen++] = rx_buf[k];
            }
        }

        msg_handle_dispatch(frame, flen);

        /* 移除已消费部分 */
        rx_len -= (tail + 1);
        memmove(rx_buf, rx_buf + tail + 1, rx_len);
    }
}
```

</details>


---

<a id="sec-9"></a>
## 9. GPS 采集与上报线程 gps_handle.c

打开 GPS 口、发 AT+QGPS=1，循环读 NMEA 语句解析定位。状态位刚变化（门/锁/报警等）时，无论是否已定位都优先主动上报一帧；已定位后按周期上报。未定位分支不会卡住状态主动上报。


### 文件：[`gps_handle.c`](geo_terminal/gps_handle.c)

- gps_thread：GPS 采集与上报线程
- gps_data_analysys：解析 NMEA 语句，取出经纬度/时间

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include "gprs_uart_show.h"
#include "geo_state.h"

static double g_rep_lat  = 0;
static double g_rep_lon  = 0;
static double g_rep_time = 0;
#define REPORT_DATE  261226

int gps_data_analysys(char gps_data_ansys[1024]);

/* GPS 采集线程：开启 GPS → 读 NMEA → 解析 → 周期上报 0x0200 */
void *gps_thread(void *arg)
{
	char gps_buf[128];
	char gps_data[1024];
	int nread, nwrite, gps_fd, at_fd;
	int ret, rep_cnt = 0;

	(void)arg;

	/* EC20 AT 口 ttyUSB2，下发 GPS 开关命令 */
	at_fd = gprs_tty_usb_open();
	tty_usb_set_1(at_fd);
	tcflush(at_fd, TCIOFLUSH);

	/* 开启 GPS（ERROR 则重试） */
	while (1) {
		nwrite = write(at_fd, GPS_START, strlen(GPS_START));
		if (nwrite == -1) {
			perror("fail to write GPS_START");
			sleep(1);
			continue;
		}
		sleep(1);
		nread = read(at_fd, gps_buf, sizeof(gps_buf));
		if (nread == -1) {
			perror("fail to read GPS_START");
			continue;
		}
		if (string_compare(gps_buf))
			break;
		else if (string_compare_error(gps_buf)) {
			write(at_fd, GPS_END, strlen(GPS_END));
			sleep(1);
			continue;
		}
	}

loop:
	if ((gps_fd = gps_tty_usb_open()) == -1)
		exit(EXIT_FAILURE);

	fcntl(gps_fd, F_SETFL, 0);
	tty_usb_set(gps_fd, 115200, 8, 1);
	tcflush(gps_fd, TCIOFLUSH);
	while (1) {
		if (isatty(gps_fd) == 0) {
			printf("errno %d: %s\n", errno, strerror(errno));
			tcflush(gps_fd, TCIOFLUSH);
			close(gps_fd);
			goto loop;
		}
		break;
	}

	while (1) {
loop1:
		nread = read(gps_fd, gps_data, sizeof(gps_data));
		if (nread == -1) {
			perror("fail to read gps data");
			sleep(1);
			continue;
		}

		ret = gps_data_analysys(gps_data);
		memset(gps_data, 0, sizeof(gps_data));

		/* 状态刚变化（舵机开/关、解锁/落锁、报警）：无论当前是否已定位，
		   都优先主动上报一帧 0x0200，用最近一次已知经纬度；
		   不能放在“未定位 continue”之后，否则未定位时状态永远报不上去。 */
		if (g_report_now) {
			g_report_now = 0;
			printf("[REPORT] 主动上报 0x0200  auth=%d door=%d lock=%d fan=%d alarm=%d fatigue=%d\n",
			       g_auth_ok, g_door_open, g_lock_open, g_fan_on, g_alarm, g_fatigue_drive);
			Position_Frame_Report(g_rep_lat, g_rep_lon, REPORT_DATE, g_rep_time);
		}

		if (ret == -1) {
			/* 未定位：静默等待，不往控制台打印，避免抢占授权码输入 */
			g_gps_fixed = 0;
			sleep(1);
			continue;
		}

		g_gps_fixed = 1;
		rep_cnt++;
		if (rep_cnt % 10 == 0) {
			Position_Frame_Report(g_rep_lat, g_rep_lon, REPORT_DATE, g_rep_time);
		}

		sleep(1);
	}

	return NULL;
}

int gps_data_analysys(char gps_data_ansys[1024])
{
	char *p = gps_data_ansys;
	char gps_data[128] = "0";
	char gps_gpgsv_data[128] = "0";
	char *pok;
	int i = 0;
	int j = 0;
	int l = 0;
	int k = 0;

	char hour[4] = "0";
	char min[4] = "0";
	char sec[4] = "0";
	while (*p != '\0')
	{
		if((*p == 'G')&&(*(p+1) == 'P')&&(*(p+2) == 'G')&&(*(p+3) == 'G')&&(*(p+4) == 'A')){
			while(*(p+i) != '\n')
			{
				gps_data[i] = *(p+i);
				i++;
			}
			break;
		}else{
			p++;
		}
	}
	i = 0;
	p = gps_data_ansys;
	while (*p != '\0')
	{
		if((*p == 'G')&&(*(p+1) == 'P')&&(*(p+2) == 'G')&&(*(p+3) == 'S')&&(*(p+4) == 'V')){
			while(*(p+i) != '\n')
			{
				gps_gpgsv_data[i] = *(p+i);
				i++;
			}
			break;
		}else{
			p++;
		}
	}
	char str[32][32];
	char str_gsv[32][32];

	memset (str,0,sizeof(str));
	memset (str_gsv,0,sizeof(str_gsv));

	while(gps_data[l]!='\0')
	{
		if((str[j][k++] = gps_data[l++]) != ',')
			continue;
		else{
			str[j][k-1] = '\0';
			j++;
			k = 0;
		}
	}
	l = 0;
	j = 0;
	k = 0;
	while(gps_gpgsv_data[l]!='\0')
	{
		if((str_gsv[j][k++] = gps_gpgsv_data[l++]) != ',')
			continue;
		else{
			str_gsv[j][k-1] = '\0';
			j++;
			k = 0;
		}
	}
	int state = atoi(str[6]);
	if (state == 0)
		return -1;

	switch (state)
	{
	case 0: strcpy(str[6],"未定位");break;
	case 1: strcpy(str[6],"非差分定位");break;
	case 2: strcpy(str[6],"差分定位");break;
	case 6: strcpy(str[6],"正在估值");break;
	default:break;
	}

	float x = atof(str[2])/100;
	float y = atof(str[4])/100;
	g_rep_lat  = atof(str[2]);
	g_rep_lon  = atof(str[4]);
	g_rep_time = atof(str[1]);

	hour[0] = str[1][0];
	hour[1] = str[1][1];
	min[0] = str[1][2];
	min[1] = str[1][3];
	sec[0] = str[1][4];
	sec[1] = str[1][5];
	int h = atoi(hour)+8;
	if (h >23)
		h-=24;
	memset(gps_data_ansys,0,sizeof(gps_data_ansys));
	sprintf(gps_data_ansys,"当前时间：%d:%s:%s\nGPS状态:%s\n当前纬度：%08f(%s)\n当前经度:%08f(%s)\n海拔高度:%s\n可视卫星总数：%s\n解算位置卫星数：%s\n"
		,h,min,sec,str[6],x,str[3],y,str[5],str[9],str_gsv[3],str[7]);

	return 0;
}
```

</details>


---

<a id="sec-10"></a>
## 10. 定位帧组帧 gps_report.c

组装 0x0200 位置报警报文：报警标志 DWORD、状态 DWORD、纬度、经度、高程/速度/方向、时间 BCD（标准 年-月-日 时-分-秒）、里程附加项，最后做异或校验和 7E 转义后发出。终端号 091111222212。


### 文件：[`gps_report.c`](geo_terminal/gps_report.c)

- main：底座遗留占位
- Position_Frame_Report：组 0x0200 并上报，对外主入口
- change_date_time：日期时间换算
- Send_To_Netcenter：按消息 ID 组帧
- net_send_frame：统一完成头/BCD/流水号/转义/校验/发送
- Xor_Checkout：逐字节异或校验

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <time.h>
#include "gprs_uart_show.h"
#include "geo_state.h"

#define INTtoBCD(a) ( ((a)/10)*16 + (a)%10 )
#define BCDtoINT(i) ((((i & 0xf0) >> 4) * 10) + (i & 0x0f))

#define NET_FRAME_HEAD  0x7e	//网络祯头标志位
#define NET_FRAME_TAIL  0x7e	//网络祯尾标志位

unsigned char terminal_ID[6] = {0x09,0x11,0x11,0x22,0x22,0x12};

//GPS报警数据数据上报
int Position_Frame_Report(double Latitude, double Longitude, long UTC_Date, double UTC_Time);

//GPS数据封装
static int Send_To_Netcenter(int instruction, int data_len, unsigned char *data);

//时间装换函数
static long change_date_time(long UTC_Date);

//校验和算法
static unsigned char Xor_Checkout(unsigned char *pStr, int size);

//$GPRMC,063901.749,A,3802.3914,N,11429.9982,E,0.00,276.78,300911,,,A*6C
//$GPGGA,065411.732,3802.3709,N,11430.0397,E,1,07,1.6,284.9,M,-14.6,M,,0000*7A

#if 0
void main(void)
{
	Position_Frame(3802.3914, 11430.0397, 181024, 110801.112);
	return;
}
#endif

//位置报警信息汇报   0x0200
int Position_Frame_Report(double Latitude, double Longitude, long UTC_Date, double UTC_Time)
{
	int i, ret = 0;
	int data_len = 0;
	int D_lat, D_lon;
	unsigned char lat[4]; //实际纬度：38.123456,扩大100万倍转换成十六进制进行传输
	unsigned char lon[4]; //实际经度：114.123456,扩大100万倍转换成十六进制进行传输
	unsigned char date[3];
	unsigned char t_bcd[3];
	unsigned char mileage[4];
	long tmp;
	double mileage_calc = 0.0;

	unsigned char data[40] = {0};

	unsigned char gnss_data1[6] = {0,0,0,0,0,0};	//高程、速度、航向给0简化。
	unsigned char give_alarm_flag[8] = {0,0,0,0,0,0,0,0};
	unsigned int alarm_flag = 0;
	unsigned int status = 0x00000002;	/* bit1 定位 */

	if (g_alarm)         alarm_flag |= (1u << 15);	/* bit15 蜂鸣器 */
	if (g_fatigue_drive) alarm_flag |= (1u << 2);	/* bit2 疲劳驾驶 */
	/* bit22 样品箱门：后端“DOOR 门开超时”告警只认这一位（黑盒实测
	   bit26 仪器舱门 / bit27 岩芯箱锁均不落 DOOR 单）。仪器舱门或岩芯箱锁
	   任一处于开启时同步置位；全关后该位清零，后端自动解除 DOOR 告警。 */
	if (g_door_open || g_lock_open) status |= (1u << 22);
	if (g_fan_on)    status     |= (1u << 23);	/* bit23 风扇 */
	if (g_auth_ok)   status     |= (1u << 25);	/* bit25 准入通过 */
	if (g_door_open) status     |= (1u << 26);	/* bit26 仪器舱门 */
	if (g_lock_open) status     |= (1u << 27);	/* bit27 岩芯箱锁 */

	give_alarm_flag[0] = (alarm_flag >> 24) & 0xff;
	give_alarm_flag[1] = (alarm_flag >> 16) & 0xff;
	give_alarm_flag[2] = (alarm_flag >>  8) & 0xff;
	give_alarm_flag[3] =  alarm_flag        & 0xff;
	give_alarm_flag[4] = (status >> 24) & 0xff;
	give_alarm_flag[5] = (status >> 16) & 0xff;
	give_alarm_flag[6] = (status >>  8) & 0xff;
	give_alarm_flag[7] =  status        & 0xff;

	memcpy(&data[data_len], &(give_alarm_flag), 8);
	data_len += 8;

	/* 本后端实测口径：报警4字节+状态4字节后直接纬度/经度，
	   不另插 4 字节保留字段；多插后端会整帧丢弃、定位/轨迹都不更新。 */
	{
		int dd = (int)(Latitude/100);
		double mm = fmod(Latitude, 100.0);
		long lat_val = (long)((dd + mm/60.0)*1000000.0 + 0.5);
		lat[0] = (lat_val >> 24) & 0xff;
		lat[1] = (lat_val >> 16) & 0xff;
		lat[2] = (lat_val >>  8) & 0xff;
		lat[3] =  lat_val        & 0xff;
	}

	for(i=0; i<4; i++)
	{
		data[data_len++] = lat[i];		//纬度
	}
	{
		int dd = (int)(Longitude/100);
		double mm = fmod(Longitude, 100.0);
		long lon_val = (long)((dd + mm/60.0)*1000000.0 + 0.5);
		lon[0] = (lon_val >> 24) & 0xff;
		lon[1] = (lon_val >> 16) & 0xff;
		lon[2] = (lon_val >>  8) & 0xff;
		lon[3] =  lon_val        & 0xff;
	}

	for(i=0; i<4; i++)
	{
		data[data_len++] = lon[i];	//经度
	}

	memcpy(&data[data_len], &(gnss_data1), 6);
	data_len += 6;

	/* 时间填充：日期一律取板子当前 RTC 日期（不再用固定陈旧日期）；
	   时分秒优先用 GPS UTC 时间（+8 转北京），未定位（UTC_Time=0）时用 RTC 时间兜底。
	   固定陈旧日期会被后端判为过期帧，latest 状态字段不落库。 */
	time_t now;
	struct tm tm_now;
	time(&now);
	localtime_r(&now, &tm_now);

	/* 后端按 JT808 标准顺序解析：年(后两位) 月 日。
	   离线轨迹传入了 UTC_Date(YYMMDD) 时优先用文件日期；为 0 时用 RTC 兜底。 */
	{
		int yr, mo, dy;
		if (UTC_Date > 0) {
			yr = UTC_Date / 10000;          // 年(后两位) YY
			mo = (UTC_Date / 100) % 100;    // 月 MM
			dy = UTC_Date % 100;             // 日 DD
		} else {
			yr = tm_now.tm_year % 100;
			mo = tm_now.tm_mon + 1;
			dy = tm_now.tm_mday;
		}
		date[0] = INTtoBCD(yr);   // 年
		date[1] = INTtoBCD(mo);   // 月
		date[2] = INTtoBCD(dy);   // 日
	}

	if (UTC_Time > 0)
	{
		//UTC_time 063901.749
		tmp = (long)UTC_Time;
		t_bcd[0] = INTtoBCD((tmp/10000%100+8) % 24);//北京时间
		t_bcd[1] = INTtoBCD(tmp/100%100);
		t_bcd[2] = INTtoBCD(tmp%100);
	}
	else
	{
		t_bcd[0] = INTtoBCD(tm_now.tm_hour);           // 时
		t_bcd[1] = INTtoBCD(tm_now.tm_min);           // 分
		t_bcd[2] = INTtoBCD(tm_now.tm_sec);            // 秒
	}


	for(i=0; i<3; i++)
	{
		data[data_len++] = date[i];	//时间 年月日
	}


	for(i=0; i<3; i++)
	{
		data[data_len++] = t_bcd[i];	//时间 时分秒
	}

	data[data_len++] = 0x01;//附加信息 里程ID
	data[data_len++] = 0x04;//附加信息 里程 长度

	mileage[0] = (unsigned long)(mileage_calc/100)/256/256/256%256;
	mileage[1] = (unsigned long)(mileage_calc/100)/256/256%256;
	mileage[2] = (unsigned long)(mileage_calc/100)/256%256;
	mileage[3] = (unsigned long)(mileage_calc/100)%256;

	for(i=0; i<4; i++)
	{
		data[data_len++] = mileage[i];	//里程值
	}

	ret = Send_To_Netcenter(0x0200, data_len, data);

	return ret;
}

//utc时间转北京时间需要+8小时，跨日、跨月、跨年时候需要特殊处理。
//也可去掉转换，直接使用utc时间上报。
long change_date_time(long UTC_Date)
{
	unsigned char max_day[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	unsigned int year, month, day;
	long UTC_Date1;

	year  = (UTC_Date%100) + 2000;
	month = UTC_Date/100%100;
	day   = UTC_Date/10000;

	if(month == 2)
	{
		if((year<3000) && (year>2000))
		{
			if(((year%4) == 0) && ((year%100) != 0))
			{
				max_day[1] = 29;
			}
			else
			{
				if((year%400) == 0)
				{
					max_day[1] = 29;
				}
				else
				{
					max_day[1] = 28;
				}
			}
		}
	}

	if(day == max_day[month - 1])
	{
		if(month == 12)
		{
			UTC_Date1 = year - 2000 + 10101;	 //year,month,day
		}
		else
		{
			UTC_Date1 = (month+1)*100 + year - 2000  + 10000;	//month,day
		}
	}
	else
	{
		UTC_Date1 += 10000;	//day
	}

	return UTC_Date1;
}


//发送到网络
int Send_To_Netcenter(int instruction, int data_len, unsigned char *data)
{
	int i, j, ret= 0, len = 0, len1 = 0, Net_Send_Datalen;
	unsigned char Net_SendBuf[1000] = {0};//网络发送缓存
	unsigned char deststring[1003] = {0};
	unsigned char sendBuf[1003] = {0};
 	unsigned char temp[25] = {0};
	unsigned char message_len[2];
	unsigned char terminal_SIM[6];

	static int message_serial_number = 0;
	int message_bag_total_num = 0;
	int message_bag_num = 0;

	message_len[0] = (data_len/256%256)&(0x03);
	message_len[1] = data_len%256;

	sendBuf[0] = NET_FRAME_HEAD;//标志位
	sendBuf[1] = instruction>>8;   //消息ID   以下是消息头
	sendBuf[2] = instruction%256;  //消息ID

	memcpy(sendBuf+3,&message_len, 2);

	memcpy(&terminal_SIM, terminal_ID, 6);//两者一样
	memcpy(&sendBuf[5], terminal_SIM, 6);//终端手机号
	memcpy(&sendBuf[11], terminal_ID, 6);//终端ID


	message_serial_number++;//消息流水号每发送一次加一


	sendBuf[17] = message_serial_number/256%256;//消息流水号
    sendBuf[18] = message_serial_number%256;

	sendBuf[19] = message_bag_total_num/256%256; //消息包封装-消息总包数
	sendBuf[20] = message_bag_total_num%256;

	sendBuf[21] = message_bag_num/256%256;       //消息包封装-包序号
	sendBuf[22] = message_bag_num%256;//

	memcpy(&sendBuf[23], data, data_len);//消息体  48

	sendBuf[data_len+23] = Xor_Checkout(&sendBuf[1], data_len+23);//从消息头开始计算异或求校验
	sendBuf[data_len+24] = NET_FRAME_TAIL;//网络帧结尾 //共len+25个字节

 #if 0
	for(i=0; i<data_len+25; i++)
	{
		printf("%02X ", sendBuf[i]);
	}
	printf(" == 1转义前\r\n");
#endif

	//数据转义:
	Net_Send_Datalen = data_len + 25;
	memset(Net_SendBuf, 0, sizeof(Net_SendBuf));
	Net_SendBuf[0] = sendBuf[0];

	for(i=1,j=1; i<Net_Send_Datalen-1; i++)//除去头尾的网络串转义0x7e->0x7d 0x02; 0x7d->0x7d 0x01;
	{
		if(*(sendBuf+i) == 0x7e)
		{
			Net_SendBuf[j++] = 0x7d;
			Net_SendBuf[j++] = 0x02;
		}
		else if(*(sendBuf+i) == 0x7d)
		{
			Net_SendBuf[j++] = 0x7d;
			Net_SendBuf[j++] = 0x01;
		}
		else
		{
			Net_SendBuf[j++] = *(sendBuf+i);
		}
	}

	Net_SendBuf[j++] = NET_FRAME_TAIL;//网络帧结尾
	Net_Send_Datalen = j;

	//车载定位数据
	printf("车载定位数据（十六进制）打印:\n");
	for(i=0; i<Net_Send_Datalen; i++) {
		printf("%02X ", Net_SendBuf[i]);
	}
	printf("\n");

	//数据上报
	ret = net_send_data(Net_SendBuf, Net_Send_Datalen);
	if (ret < 0)
		printf("[NET] 0x%04X 发送失败（socket 未连上或链路断开）\n", instruction);
	else
		printf("[NET] 0x%04X 已发送 %d 字节\n", instruction, ret);

	return ret < 0 ? -1 : 1;
}

/* 统一组包发送包装：供 auth/msg_handle 等模块按消息 ID 上报 */
int net_send_frame(int instruction, int data_len, unsigned char *data)
{
	return Send_To_Netcenter(instruction, data_len, data);
}

unsigned char Xor_Checkout(unsigned char *pStr, int size)
{
	int i;
	unsigned char x_or;

	x_or = *pStr;
	for(i=1; i<size ; i++)
	{
		x_or ^= *(pStr+i);
	}
	return x_or;
}
```

</details>


---

<a id="sec-11"></a>
## 11. 离线轨迹 track

读取程序目录下的坐标文本文件（9 列：日期 时间 经度 纬度 高程 速度 航向 卫星数 里程），逐点按 0x0200 上报。文件时间为北京时，先转 UTC，组帧时再 +8 回北京时；相邻点间隔可配置，默认 1500ms。


### 文件：[`track.h`](geo_terminal/track.h)

- track_upload：filename 为 NULL 用默认轨迹文件；interval_ms 为 NULL/0/非法用默认 1500ms

<details>
<summary>展开 / 收起完整代码</summary>

```c
#ifndef __TRACK_H__
#define __TRACK_H__

/*
 * 上传历史路径（离线轨迹）：
 * 读取程序目录下预存的历史坐标文本文件，逐点按 0x0200 协议格式上报服务器，
 * 用于勘探路线 / 运输轨迹 / 巡查路线的回放展示。
 * filename:   历史坐标文件名；为 NULL 时用默认轨迹文件。
 * interval_ms: 相邻点上报间隔（毫秒）；为 NULL / 0 / 非法值时用内部默认 1500ms。
 * 返回：成功上报点数；失败返回 -1。
 */
int track_upload(const char *filename, const char *interval_ms);

#endif /* __TRACK_H__ */
```

</details>


### 文件：[`track.c`](geo_terminal/track.c)

- deg_to_ddmm：十进制度转 DDMM.mmm 格式
- track_upload：逐行解析坐标，转 UTC 后调用 Position_Frame_Report，按间隔延时

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "gprs_uart_show.h"
#include "track.h"

#define DEFAULT_TRACK_FILE      "geotrack_shijiazhuang_beijing_tianjin_shanghai.txt"
#define TRACK_POINT_INTERVAL_MS 1500   /* 相邻轨迹点上报间隔（毫秒），可按演示节奏调整 */

/* 十进制度 -> DDMM.mmm（与 gps_report 坐标输入口径一致） */
static double deg_to_ddmm(double deg)
{
    int d = (int)deg;
    double m = (deg - d) * 60.0;
    return d * 100.0 + m;
}

int track_upload(const char *filename, const char *interval_ms)
{
    const char *path = (filename && filename[0]) ? filename : DEFAULT_TRACK_FILE;
    FILE *fp = fopen(path, "r");
    char line[160];
    int points = 0;
    long gap = atol(interval_ms);
    if (gap <= 0)
        gap = TRACK_POINT_INTERVAL_MS;   /* 缺省 / 非法间隔用默认值 */

    if (fp == NULL) {
        printf("[TRACK] 打不开轨迹文件: %s\n", path);
        return -1;
    }
    printf("[TRACK] 开始上传历史轨迹: %s（间隔 %ld ms）\n", path, gap);

    while (fgets(line, sizeof(line), fp) != NULL) {
        char date[8] = {0}, time[8] = {0};
        double lon, lat, elev, speed, mileage;
        int heading, sats;
        int yymmdd, hhmmss, hh, mm, ss;
        double utc_time;
        double lat_ddmm, lon_ddmm;

        /* 列: 日期 时间 经度 纬度 高程 速度 航向 卫星数 里程 */
        if (sscanf(line, "%7s %7s %lf %lf %lf %lf %d %d %lf",
                   date, time, &lon, &lat, &elev, &speed,
                   &heading, &sats, &mileage) != 9)
            continue;   /* 表头 / 空行 */

        yymmdd = atoi(date);
        hhmmss = atoi(time);
        hh = hhmmss / 10000;
        mm = (hhmmss / 100) % 100;
        ss = hhmmss % 100;

        /* 文件时间为北京时间，先转成 UTC；上报函数组帧时会再 +8 回到北京时 */
        hh -= 8;
        if (hh < 0) { hh += 24; yymmdd -= 1; }   /* 跨日简单回退（演示轨迹不跨日） */
        utc_time = hh * 10000.0 + mm * 100.0 + ss;

        lat_ddmm = deg_to_ddmm(lat);
        lon_ddmm = deg_to_ddmm(lon);

        Position_Frame_Report(lat_ddmm, lon_ddmm, yymmdd, utc_time);
        points++;
        printf("[TRACK] 点%d: %.6f, %.6f  时间%s\n", points, lat, lon, time);

        usleep(gap * 1000);
    }

    fclose(fp);
    printf("[TRACK] 轨迹上传完成，共 %d 个点\n", points);
    return points;
}
```

</details>


---

<a id="sec-12"></a>
## 12. 状态指示灯 led

通过 /dev/led 字符设备 ioctl 控制红/绿/蓝三色灯（LED_ON/LED_OFF 为厂家常量，入参为颜色字符）。线程按计时跑灯效：前 1 分钟蓝闪，满 1 分钟后红-蓝-绿交替。


### 文件：[`led.h`](geo_terminal/led.h)

- led_open：打开 /dev/led 字符设备
- led_thread：指示灯线程入口

<details>
<summary>展开 / 收起完整代码</summary>

```c
#ifndef __LED_H__
#define __LED_H__

/*
 * 运行状态指示灯模块（计时从准入认证通过那一刻起算）：
 *   认证通过前 / 通过后 1 分钟内：绿灯亮 200ms，灭 300ms，循环
 *   认证通过超过 1 分钟：红-绿-蓝 各亮 100ms 灭 500ms，循环交替
 *
 * LED 走板载字符设备 /dev/led（驱动 fs6818_led.ko），ioctl 控制：
 *   LED_ON=_IOW('L',0,int)=0x40044c00，LED_OFF=_IOW('L',1,int)=0x40044c01，
 *   入参为颜色字符 'r'/'g'/'b'。上板需先 insmod 驱动并 mknod /dev/led c 500 0。
 */

/* 打开 /dev/led 字符设备，失败返回 -1（不阻断主流程） */
int led_open(void);

/* 指示灯线程入口，参数暂留 */
void *led_thread(void *arg);

#endif /* __LED_H__ */
```

</details>


### 文件：[`led.c`](geo_terminal/led.c)

- quiet_console_log：压低内核控制台级别，屏蔽灯效刷屏
- led_cmd：ioctl 开/关某颜色
- led_blink：某色亮 on_ms 再灭 off_ms
- led_open：打开设备，失败不阻断主流程
- led_thread：前 60 秒蓝闪，之后红-蓝-绿交替

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <sys/ioctl.h>
#include "led.h"

/* 排查版本号：上板串口出现 [LED] v25.1 即表示跑的是最新版 */
#define LED_VER "v25.1"

/* 程序启动后绿灯阶段时长（秒）；超过后切红绿蓝交替 */
#define GREEN_PHASE_SEC 60

/*
 * 驱动接口（反汇编 fs6818_led.ko + 厂家 led_test 双重确认）：
 *   节点 /dev/led，open O_RDWR 常驻 fd；
 *   LED_ON  = 0x40044c00（等价 _IOW('L',0,int)）
 *   LED_OFF = 0x40044c01（等价 _IOW('L',1,int)）
 *   第三参数传 4 字节干净 int，值为颜色字符：'r'=红 'g'=绿 'b'=蓝。
 * 上板前需先 insmod fs6818_led.ko 并 mknod /dev/led c 500 0。
 */
#define LED_DEV "/dev/led"
#define LED_ON  0x40044c00u
#define LED_OFF 0x40044c01u

#define C_RED  'r'
#define C_GREEN 'g'
#define C_BLUE 'b'

static int led_fd = -1;

static void led_cmd(char color, int on)
{
    int v = (unsigned char)color;   /* 4 字节干净 int，高 3 字节为 0 */
    if (led_fd < 0)
        return;
    ioctl(led_fd, on ? LED_ON : LED_OFF, &v);
}

/* 压低内核控制台级别，屏蔽驱动 KERN_INFO 的灯 ON/OFF 刷屏；失败不影响主流程 */
static void quiet_console_log(void)
{
    FILE *f = fopen("/proc/sys/kernel/printk", "w");
    if (f) {
        fprintf(f, "5 4 7 7\n");
        fclose(f);
    }
}

/* 亮 c 色 on_ms 毫秒，再灭 off_ms 毫秒（同色 ON、同色 OFF） */
static void led_blink(char c, int on_ms, int off_ms)
{
    led_cmd(c, 1);
    usleep(on_ms * 1000);
    led_cmd(c, 0);
    usleep(off_ms * 1000);
}

int led_open(void)
{
    led_fd = open(LED_DEV, O_RDWR);
    if (led_fd < 0) {
        printf("[LED] %s open %s error: %s（检查 /dev/led 节点与 fs6818_led.ko）\n",
               LED_VER, LED_DEV, strerror(errno));
        return -1;
    }
    printf("[LED] %s /dev/led opened, fd=%d\n", LED_VER, led_fd);
    quiet_console_log();
    return 0;
}

void *led_thread(void *arg)
{
    (void)arg;
    time_t boot_start = time(NULL);

    while (1) {
        int elapsed = (int)(time(NULL) - boot_start);

        if (elapsed < GREEN_PHASE_SEC) {
            /* 前 1 分钟：蓝 200ms 灭 300ms */
            led_blink(C_BLUE, 200, 300);
        } else {
            /* 满 1 分钟：红100灭500 → 蓝100灭500 → 绿100灭500 */
            led_blink(C_RED,   100, 500);
            led_blink(C_BLUE,  100, 500);
            led_blink(C_GREEN, 100, 500);
        }
    }
    return NULL;
}
```

</details>


---

<a id="sec-13"></a>
## 13. 光电门 photo

读取 /dev/light_E：读到 1=遮挡，映射为岩芯箱锁解锁(开)；读到 0=无遮挡，映射为落锁(关)。只更新箱锁状态并请求上报，不直接驱动舵机；节点未就绪周期重试，读失败关闭重开。落锁时同步解除全部报警（蜂鸣停、疲劳/超时位清零）。


### 文件：[`photo.h`](geo_terminal/photo.h)

- photo_open：打开光电门节点
- photo_thread：采集线程入口

<details>
<summary>展开 / 收起完整代码</summary>

```c
#ifndef __PHOTO_H__
#define __PHOTO_H__

/* 光电开关（光电门）采集：节点 /dev/light_E */
int photo_open(void);
void *photo_thread(void *arg);

#endif /* __PHOTO_H__ */
```

</details>


### 文件：[`photo.c`](geo_terminal/photo.c)

- photo_open：打开 /dev/light_E，失败可重试
- photo_thread：读遮挡值映射箱锁；状态变化时置上报请求；落锁解除全部报警

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include "photo.h"
#include "geo_state.h"
#include "alarm.h"

#define PHOTO_DEV "/dev/light_E"
#define PHOTO_RETRY_MS 2000

static int photo_fd = -1;

/* 打开光电门节点；失败不阻断主程序，线程内会周期重试 */
int photo_open(void)
{
    if (photo_fd >= 0)
        return 0;

    photo_fd = open(PHOTO_DEV, O_RDWR);
    if (photo_fd < 0) {
        printf("[PHOTO] open %s error: %s\n", PHOTO_DEV, strerror(errno));
        return -1;
    }
    printf("[PHOTO] %s opened\n", PHOTO_DEV);
    return 0;
}

/*
 * 光电门采集线程：
 * read 读到 1 = 遮挡(shade) -> 岩芯箱锁解锁(开) g_lock_open=1
 * read 读到 0 = 无遮挡(no shade) -> 岩芯箱锁落锁 g_lock_open=0
 * 仅更新箱锁状态并请求主动上报，不直接驱动舵机。
 */
void *photo_thread(void *arg)
{
    (void)arg;

    while (1) {
        /* 节点尚未就绪（驱动没加载/没插好）：周期重试打开，不退出线程 */
        if (photo_fd < 0) {
            photo_open();
            if (photo_fd < 0) {
                usleep(PHOTO_RETRY_MS * 1000);
                continue;
            }
        }

        int val = 0;
        int n = read(photo_fd, &val, sizeof(val));

        if (n != (int)sizeof(val)) {
            /* 读失败：关闭旧 fd 后重试，避免挂在失效节点上 */
            printf("[PHOTO] read fail n=%d errno=%d (%s)\n", n, errno, strerror(errno));
            close(photo_fd);
            photo_fd = -1;
            usleep(PHOTO_RETRY_MS * 1000);
            continue;
        }

        int lock = (val == 1) ? 1 : 0;

        if (lock != g_lock_open) {
            g_lock_open = lock;

            if (lock == 0) {
                /* 拿开光电门、箱锁落锁：解除全部报警（蜂鸣停 + 疲劳/超时位清零），回到正常状态 */
                g_fatigue_drive = 0;
                alarm_off();
                printf("[PHOTO] 落锁，报警已全部解除\n");
            }

            g_report_now = 1;
            printf("[PHOTO] 岩芯箱锁 %s (光电值=%d)\n",
                   lock ? "解锁(开)" : "落锁(关)", val);
        }

        usleep(200000);
    }

    return NULL;
}
```

</details>


---

<a id="sec-14"></a>
## 14. 底座遗留界面 menu_show.c

课程底座课件自带的短信/电话/GPS 测试菜单界面函数，主程序当前流程未调用，保留以便对照。


### 文件：[`menu_show.c`](geo_terminal/menu_show.c)

- gprs_menu_show：GPRS 主菜单
- msg_menu_show / msg_content_show / msg_send_success_show：短信相关界面
- phone_menu_show：电话输入界面
- gps_uart_menu_show / gps_data_show / gps_reset_menu_show / gps0_menu_show：GPS 相关界面
- goodbye_menu_show：退出界面

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include "gprs_uart_show.h"

char phone_num[15];
char msg_content[256];

/*GPRS主界面显示*/

extern int  gprs_menu_show(void)
{
	int gprs_mode_num , a , b;
#if !DEBUG
	system("reset");
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("# <1> . 短信测试                              #\n");
	printf("# <2> . 电话测试                              #\n");
	printf("# <3> . GPS功能测试                           #\n");
	printf("# <4> . 退出                                  #\n");
	printf("# 请选择您需要的功能,输入：1、2、3、4         #\n");
	printf("#>>>:");
	while(1)
	{
		scanf("%d", &a);
		getchar();
		if(a >= 1 && a <= 4)
		{
			gprs_mode_num = a;
			break;
		}
		else
		{
			printf("# 输入错误，请重新输入！                      #\n");
			printf("#                                             #\n");
			printf("#>>>:");
		}
	}

	return gprs_mode_num;
}



/*发短信功能测试菜单显示*/
extern int msg_menu_show(void)
{
	int msg_option , a;
#if !DEBUG
	system("reset");
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("# <1> . 文本模式                              #\n");
	printf("# <2> . 返回上一级                            #\n");
	printf("# 请选择发送模式,输入：1、2                   #\n");
	printf("#>>>:");
	while(1)
	{
		scanf("%d" , &a);
		getchar();
		printf("#如果5S钟内界面没有跳转，请重新插入或复位模块。 #\n");
		if(a >= 1 && a<= 3)
		{
			msg_option = a;
			break;
		}
		else
		{
			printf("# 输入错误，请重新输入！                      #\n");
			printf("#                                             #\n");
			printf("#>>>:");
		}

	}
	return msg_option;
}




/*短信发送成功显示界面*/
extern void msg_send_success_show(void)
{
#if !DEBUG
	system("reset");
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("#                                             #\n");
	printf("#               短信发送成功！                #\n");
	printf("#                                             #\n");
	printf("###############################################\n");
	sleep(3);
}




/*输入短信内容界面显示*/
extern char* msg_content_show(char msg_content[256])
{
	int ninput;
	char *q;
#if !DEBUG
	system("reset");
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("#                                             #\n");
	printf("#          请输入您要发送的短信内容！         #\n");
	printf("#                                             #\n");
	printf("#>>>:");

	memset(msg_content, 0, sizeof(msg_content));
	ninput = scanf("%[^\n]" , msg_content);
	getchar();
	printf("# 请稍后...                                   #\n");
	q = msg_content;

	return q;
}




/*打电话功能测试菜单显示*/
extern char* phone_menu_show(char phone_num[12])
{
	char *p;
	int rxnum;
#if !DEBUG
	system("reset");
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("#请输入对方电话号码，eg:155****9562           #\n");
	printf("#>>>:");
	while(1)
	{
		memset(phone_num , 0 , 12);
		rxnum = scanf("%s" , phone_num);
		getchar();
		sleep(2);
		if(phone_num[0] != 49 || strlen(phone_num) != 11)
		{
			printf("# 输入错误，请重新输入！                      #\n");
			printf("#                                             #\n");
			printf("#>>>:");
		}
		else
		{
			break;
		}
	}
	p = phone_num;
	return p;
}



/*退出界面显示*/
extern int goodbye_menu_show(void)
{
#if !DEBUG
	system("reset");
#endif
	printf("###############################################\n");
	printf("#                                             #\n");
	printf("#               感谢使用，再见！              #\n");
	printf("#                                             #\n");
	printf("#                    Wellcom to www.hqyj.dev  #\n");
	printf("###############################################\n");
	exit(1);
}



/*GPS复位提示菜单显示*/
extern void gps_reset_menu_show(void)
{
#if !DEBUG
	system("reset");
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("#                                             #\n");
	printf("#                请快速按复位键...            #\n");
	printf("#                                             #\n");
	printf("###############################################\n");

}


/*GPS串口设备文件选择菜单显示*/
extern unsigned char gps_uart_menu_show(void)
{
	unsigned char gps_file_num;
#if !DEBUG
	system("reset");
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("#                                             #\n");
	printf("# 请用USB线将GPS跟PC端连接，                  #\n");
	printf("# 并输入GPS设备文件号(eg:0,1,2...)            #\n");
	printf("#                                             #\n");
	printf("#>>>:");
	while(1)
	{
		gps_file_num = getchar();
		getchar();
		if(gps_file_num  < 48 || gps_file_num > 57)
		{
			printf("# 输入错误，请重新输入!                           #\n");
			printf("#                                                 #\n");
			printf("#>>>:");
		}
		else
		{
			break;
		}
	}
	return gps_file_num;
}


/*GPS数据显示菜单*/
extern void gps_data_show(char gps_data[1024], int second)
{
	int i;
	printf("\n");
	printf("-------------------------------------------------\n");
	printf("-  *  -     ***  GPS 采集数据显示  ***    -  *  -\n");
	printf("------                                     ------\n");
	printf("-  *  -          %ds后返回主页面          -  *  -\n", second);
	printf("-------------------------------------------------\n");

	for(i = 0; i < strlen(gps_data)+1; i++)
	{
		printf("%c", gps_data[i]);
	}
}
/*GPS未定位状态*/
extern int gps0_menu_show(void)
{
	printf("###############################################\n");
	printf("#                GPS 未定位                   #\n");
	printf("#          请稍等或将天线移至空旷地带         #\n");
	printf("###############################################\n");
	return 0;
}
```

</details>


---

<a id="sec-15"></a>
## 15. 主流程 main.c

初始化各模块、创建 LED / RFID / GPS / 网络 / 光电门线程，然后进入串口命令循环：alarm 报警自测、servo 舵机管理、uppath 上传离线轨迹；其余输入按授权码上报准入。


### 文件：[`main.c`](geo_terminal/main.c)

- main：初始化 LED/舵机/蜂鸣/光电门/网络，创建各线程，进入命令行循环
- 命令分发：alarm / servo / uppath，其余输入走 auth_report_code

<details>
<summary>展开 / 收起完整代码</summary>

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include "gprs_uart_show.h"
#include "auth.h"
#include "rfid.h"
#include "servo.h"
#include "alarm.h"
#include "track.h"
#include "led.h"
#include "photo.h"
#include "geo_state.h"

static pthread_t tid_rfid;
static pthread_t tid_gps;
static pthread_t tid_net;
static pthread_t tid_led;
static pthread_t tid_photo;

int main(void)
{
    int i;
    char line[128] = {0};
    char low[128] = {0};
    char *cmd = NULL, *arg = NULL, *gap = NULL;

    auth_init();

    /* LED 优先打开并先起灯线程，让状态灯在舵机/蜂鸣/网络/读卡等之前先跑起来 */
    if (led_open() != 0)
        printf("[MAIN] 指示灯打开失败（检查 /dev/led 与 fs6818_led.ko）\n");
    if (pthread_create(&tid_led, NULL, led_thread, NULL) != 0)
        printf("[MAIN] LED 线程创建失败\n");

    if (servo_open() != 0)
        printf("[MAIN] 舵机打开失败（检查 /dev/my_servo 与驱动）\n");
    if (alarm_open() != 0)
        printf("[MAIN] 蜂鸣器打开失败（检查 /dev/pwm 与驱动）\n");

    if (photo_open() != 0)
        printf("[MAIN] 光电门打开失败（检查 /dev/light_E 与 light_electric_driver.ko）\n");

    if (net_init() != 0)
        printf("[MAIN] 平台连接失败，发送/接收时会自动重连\n");

    pthread_create(&tid_rfid, NULL, rfid_thread, NULL);
    pthread_create(&tid_gps, NULL, gps_thread, NULL);
    pthread_create(&tid_net, NULL, net_recv_thread, NULL);
    pthread_create(&tid_photo, NULL, photo_thread, NULL);

    printf("=== 地质勘探终端已启动 ===\n");
    printf("命令：alarm=报警自测  servo=舵机管理  uppath [文件名] [间隔ms]=上传历史轨迹；刷队员卡后直接输入3位授权码回车上报；Ctrl+C 退出\n");

    while (1) {
        /* 准入通过后，网络线程会置位此标志，主线程弹出手动舵机菜单 */
        if (g_servo_menu_request) {
            g_servo_menu_request = 0;
            servo_manual_menu();
            continue;
        }

        printf(">>> ");
        fflush(stdout);
        memset(line, 0, sizeof(line));
        if (fgets(line, sizeof(line), stdin) == NULL)
            break;

        /* 去掉结尾换行/回车 */
        for (i = 0; line[i] != '\0'; i++) {
            if (line[i] == '\n' || line[i] == '\r') {
                line[i] = '\0';
                break;
            }
        }

        if (line[0] == '\0')
            continue;

        /* 命令词统一转小写后匹配，大小写不敏感 */
        for (i = 0; line[i] != '\0'; i++)
            low[i] = (line[i] >= 'A' && line[i] <= 'Z') ? line[i] + 32 : line[i];
        low[i] = '\0';

        cmd = strtok(low, " \t");
        arg = strtok(NULL, " \t");
        gap = strtok(NULL, " \t");
        if (cmd == NULL)
            continue;

        if (strcmp(cmd, "alarm") == 0) {
            alarm_manual_menu();
            continue;
        } else if (strcmp(cmd, "servo") == 0) {
            servo_manual_menu();
            continue;
        } else if (strcmp(cmd, "uppath") == 0) {
            /* 上传历史轨迹：uppath [文件名] [间隔ms]；缺省文件名/间隔走默认值 */
            track_upload(arg, gap);
            continue;
        }

        /* 其余输入按授权码上报 */
        if (!auth_card_valid()) {
            printf("[AUTH] 未读到队员卡，请先刷卡\n");
            continue;
        }
        auth_report_code(line);

        /* 等待 0x8816 准入应答置位菜单请求，最多约 3 秒 */
        for (i = 0; i < 30 && !g_servo_menu_request; i++)
            usleep(100000);
    }

    pthread_join(tid_rfid, NULL);
    return 0;
}
```

</details>


---

<a id="sec-16"></a>
## 16. 编译脚本 Makefile

交叉编译工具链 arm-none-linux-gnueabi-gcc，静态链接 -static -lm -pthread；make clean 清理中间产物。


### 文件：[`Makefile`](geo_terminal/Makefile)

- OBJS：全部目标文件列表
- geo_terminal：链接生成最终可执行文件
- %.o：每个 .c 单独编译
- clean：删除 *.o 和 geo_terminal

<details>
<summary>展开 / 收起完整代码</summary>

```makefile
CC=arm-none-linux-gnueabi-gcc
AFLAGS=-c -g -Wall

OBJS=main.o geo_state.o auth.o rfid.o servo.o alarm.o msg_handle.o GPRS_uart_show.o gprs_file_handle.o gps_handle.o menu_show.o net.o gps_report.o track.o led.o photo.o

geo_terminal :$(OBJS)
	$(CC) $(OBJS) -o geo_terminal -static -lm -pthread

%.o: %.c
	$(CC) $(AFLAGS) -o $@ $<

clean:
	rm -f *.o geo_terminal
```

</details>


---

by汐蓝云鸢

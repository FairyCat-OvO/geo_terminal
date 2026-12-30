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

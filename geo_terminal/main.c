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

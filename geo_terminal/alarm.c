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

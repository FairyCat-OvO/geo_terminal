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

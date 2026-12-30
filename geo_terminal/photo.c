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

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

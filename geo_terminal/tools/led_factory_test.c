/*
 * 由厂家 led_test 二进制反汇编还原的最简点灯对照程序。
 * 逻辑与厂家完全一致：红 → 绿 → 蓝，各亮 1 秒、灭 1 秒，循环。
 *
 * 交叉编译（Ubuntu 虚拟机）：
 *   arm-none-linux-gnueabi-gcc led_factory_test.c -o led_factory_test -static
 *
 * 上板前提：先 insmod 驱动、建好节点
 *   insmod /app/fs6818_led.ko
 *   mknod /dev/led c 500 0
 * 然后运行：
 *   ./led_factory_test   （或现成厂家二进制 ./led_test）
 *
 * 对照目的：
 *   - 这个程序在板子上能正常红/绿/蓝闪烁 → ioctl 通路、驱动、节点、硬件都正常，
 *     问题只在 geo_terminal 集成层（线程/状态机/二进制版本）；
 *   - 这个程序也不闪 → 板子环境（驱动/节点）没就绪，先别急着改 geo_terminal。
 *
 * 注意：第三参数必须传 4 字节干净 int（高 3 字节为 0），不能传 char 变量——
 *   驱动 copy_from_user 拷 4 字节并按 32 位整字比较颜色，char 后面 3 字节是
 *   栈垃圾会整字失配、GPIO 不动作。
 */
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdio.h>
#include <stdlib.h>

#define LED_ON  0x40044c00u   /* 厂家常量池读出，等价 _IOW('L',0,int)  */
#define LED_OFF 0x40044c01u   /* 厂家常量池读出，等价 _IOW('L',1,int)  */

static void led_cmd(int fd, char color, int on)
{
    int v = (unsigned char)color;   /* 4 字节干净 int，高 3 字节为 0 */
    ioctl(fd, on ? LED_ON : LED_OFF, &v);
}

int main(void)
{
    int fd;

    fd = open("/dev/led", O_RDWR);
    if (fd < 0) {
        perror("open /dev/led");
        exit(1);
    }
    printf("factory led test start, fd=%d\n", fd);

    while (1) {
        led_cmd(fd, 'r', 1); sleep(1);
        led_cmd(fd, 'r', 0); sleep(1);

        led_cmd(fd, 'g', 1); sleep(1);
        led_cmd(fd, 'g', 0); sleep(1);

        led_cmd(fd, 'b', 1); sleep(1);
        led_cmd(fd, 'b', 0); sleep(1);
    }
    return 0;
}

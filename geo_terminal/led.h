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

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

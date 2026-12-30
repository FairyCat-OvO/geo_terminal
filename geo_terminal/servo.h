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

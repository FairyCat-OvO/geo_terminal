#ifndef __GEO_STATE_H__
#define __GEO_STATE_H__

/*
 * 全局业务状态（各线程共享，0/1 语义见下）
 * 状态位/报警位最终随 0x0200 位置报警报文上报。
 */

/* 准入结果：0 未认证/失败，1 准入通过（0x8816 应答后置位） */
extern volatile int g_auth_ok;
/* 仪器舱门：0 关，1 开（舵机联动） */
extern volatile int g_door_open;
/* 岩芯箱锁：0 锁，1 开（舵机联动） */
extern volatile int g_lock_open;
/* 蜂鸣器报警：0 解除，1 报警（0x8818/0x8811 联动） */
extern volatile int g_alarm;
/* 疲劳驾驶：0 非疲劳，1 疲劳（0x8818=1 置位，报警标志 bit2） */
extern volatile int g_fatigue_drive;
/* 风扇/继电器：0 关，1 开（0x8812 联动，可选） */
extern volatile int g_fan_on;
/* 准入通过后请求主线程弹出手动舵机管理菜单：0 不请求，1 请求 */
extern volatile int g_servo_menu_request;
/* 状态/报警发生变化，请求 GPS 线程优先主动上报一帧 0x0200 */
extern volatile int g_report_now;

/* 网络是否已连上平台：1 在线，0 断线（net.c 维护） */
extern volatile int g_net_online;
/* GPS 是否已定位：1 定位成功，0 未定位（gps_handle.c 维护） */
extern volatile int g_gps_fixed;
/* 启动阶段：1 程序刚启动，指示灯走启动闪烁；联网后由 net 线程清 0 */
extern volatile int g_boot;

#endif /* __GEO_STATE_H__ */

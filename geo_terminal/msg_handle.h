#ifndef __MSG_HANDLE_H__
#define __MSG_HANDLE_H__

/*
 * 平台下行报文处理：接收线程把 TCP 收到的字节流喂进来，
 * 这里完成组帧、转义还原、校验、分发到舵机/蜂鸣器/准入状态。
 */

/* 喂入一段收到的报文字节 */
void msg_handle_feed(unsigned char *data, int len);

#endif /* __MSG_HANDLE_H__ */

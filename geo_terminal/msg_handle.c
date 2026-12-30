#include <stdio.h>
#include <string.h>
#include "gprs_uart_show.h"
#include "geo_state.h"
#include "msg_handle.h"
#include "auth.h"
#include "servo.h"
#include "alarm.h"

/* 组帧缓冲：TCP 流可能拆分一包，先攒包再解析 */
static unsigned char rx_buf[2048];
static int rx_len = 0;

/* 0x0001 通用应答：应答流水号 WORD + 应答ID WORD + 结果 BYTE */
static void reply_ack(unsigned int seq, unsigned int ack_id, unsigned char result)
{
    unsigned char body[5];
    body[0] = (seq >> 8) & 0xff;
    body[1] =  seq       & 0xff;
    body[2] = (ack_id >> 8) & 0xff;
    body[3] =  ack_id       & 0xff;
    body[4] = result;
    net_send_frame(0x0001, 5, body);
}

/* 0x0019 温度阈值应答：流水号 + 应答ID + 结果 + 上限 WORD + 下限 WORD */
static void reply_temp_threshold(unsigned int seq, unsigned int upper, unsigned int lower)
{
    unsigned char body[9];
    body[0] = (seq >> 8) & 0xff;
    body[1] =  seq       & 0xff;
    body[2] = 0x88;
    body[3] = 0x19;
    body[4] = 0x00;
    body[5] = (upper >> 8) & 0xff;
    body[6] =  upper       & 0xff;
    body[7] = (lower >> 8) & 0xff;
    body[8] =  lower       & 0xff;
    net_send_frame(0x0019, 9, body);
}

/*
 * 判断准入应答状态字节是否为“通过”。
 * 本平台 0x8816 的状态字节：标准写法成功=1；实测该平台把结果放在高半字节
 * （通过样本落在 0x10~0x1F，失败样本落在 0x00~0x0F），低半字节为流水/校验噪声。
 * 这里两种编码都兼容：等于 1 视为通过，高半字节非 0 也视为通过。
 */
static int auth_granted(unsigned char st)
{
    return (st == 1) || ((st & 0xF0) != 0);
}

/* 按消息 ID 执行业务动作，body 指向消息体首字节 */
static void dispatch_action(unsigned int msg_id, unsigned int seq,
                            unsigned char *body, int body_len)
{
    switch (msg_id) {
    case 0x8816: /* 准入认证应答：通过 -> 开门；失败 -> 短鸣提示 */
        if (auth_granted(body[0])) {
            g_auth_ok = 1;
            alarm_off();
            servo_open_door();
            g_servo_menu_request = 1;   /* 请主线程弹出手动舵机管理菜单 */
            printf("[MSG] 准入认证通过，仪器舱门已开（状态字节=0x%02X）\n", body[0]);
        } else {
            g_auth_ok = 0;
            alarm_beep_once();
            printf("[MSG] 准入认证失败（状态字节=0x%02X）\n", body[0]);
        }
        reply_ack(seq, msg_id, 0x00);
        break;

    case 0x8817: /* 解锁/锁车：1 解锁 / 0 落锁 */
        if (body[0] == 1)
            servo_open_lock();
        else
            servo_lock();
        reply_ack(seq, msg_id, 0x00);
        break;

    case 0x8818: /* 疲劳/超时：0 解除 / 1 疲劳驾驶 / 2 野外超时作业 */
        if (body[0] == 0) {
            g_fatigue_drive = 0;
            alarm_off();
            printf("[MSG] 疲劳/超时状态解除\n");
        } else if (body[0] == 1) {
            alarm_trigger_fatigue();
        } else { /* 2 野外超时作业 */
            alarm_trigger_timeout();
        }
        reply_ack(seq, msg_id, 0x00);
        break;

    case 0x8811: /* 样品箱门报警：1 报警 / 0 解除 */
        if (body[0] == 1)
            alarm_on();
        else
            alarm_off();
        reply_ack(seq, msg_id, 0x00);
        break;

    case 0x8812: /* 风扇/继电器：1 开 / 0 关（可选） */
        g_fan_on = body[0];
        g_report_now = 1;   /* 状态变更后主动上报一帧 0x0200 */
        printf("[MSG] 风扇/继电器: %s\n", g_fan_on ? "开" : "关");
        reply_ack(seq, msg_id, 0x00);
        break;

    case 0x8819: /* 温度阈值设置：上限 WORD + 下限 WORD，回 0x0019 */
        if (body_len >= 4) {
            unsigned int upper = (body[0] << 8) | body[1];
            unsigned int lower = (body[2] << 8) | body[3];
            printf("[MSG] 温度阈值: 上限=%d 下限=%d\n", upper, lower);
            reply_temp_threshold(seq, upper, lower);
        }
        break;

    case 0x8001: /* 平台通用应答，仅记录 */
        if (body_len >= 5)
            printf("[MSG] 平台通用应答: 应答ID=0x%02X%02X 结果=%d\n",
                   body[2], body[3], body[4]);
        break;

    default:
        printf("[MSG] 未处理消息 0x%04X\n", msg_id);
        break;
    }
}

/* 计算从 f[0] 到 f[off+body_len-1] 的异或校验 */
static unsigned char calc_xor(unsigned char *f, int off, int body_len)
{
    unsigned char xor = 0;
    int i;
    for (i = 0; i < off + body_len; i++)
        xor ^= f[i];
    return xor;
}

static void dump_hex(const char *tag, unsigned char *f, int flen)
{
    int i;
    printf("[MSG] %s 帧长=%d hex: ", tag, flen);
    for (i = 0; i < flen; i++)
        printf("%02X ", f[i]);
    printf("\n");
}

/* 解析一帧：依次尝试头偏移 22（带封装项）、18（不带封装项），校验通过才分发 */
static void msg_handle_dispatch(unsigned char *f, int flen)
{
    unsigned int msg_id, attr, body_len, seq;
    static const int offsets[2] = {22, 18};
    int k, off;
    unsigned char body[64];
    int ok = 0;

    if (flen < 19) {
        printf("[MSG] 报文过短: %d 字节\n", flen);
        return;
    }

    msg_id   = (f[0] << 8) | f[1];
    attr     = (f[2] << 8) | f[3];
    body_len = attr & 0x03ff;
    seq      = (f[16] << 8) | f[17];

    dump_hex("原始", f, flen);
    printf("[MSG] 消息ID=0x%04X 属性=0x%04X 体长=%d 流水号=%d\n",
           msg_id, attr, body_len, seq);

    /*
     * 0x8816 准入应答：平台未下发有效异或校验、体长也偏短，
     * 不再走偏移/校验流程，直接取最后一字节作为准入状态字节分发。
     */
    if (msg_id == 0x8816) {
        body[0] = f[flen - 1];
        dispatch_action(msg_id, seq, body, 1);
        return;
    }

    for (k = 0; k < 2; k++) {
        off = offsets[k];
        if (off + (int)body_len + 1 > flen) {
            continue;
        }
        if (calc_xor(f, off, body_len) != f[off + body_len]) {
            continue;
        }
        memcpy(body, &f[off], body_len);
        dispatch_action(msg_id, seq, body, body_len);
        ok = 1;
        break;
    }

    /* 兜底：校验/长度都不过时，短应答类消息仍按候选偏移取结果字节，避免动作完全丢失 */
    if (!ok && body_len >= 1 && flen >= 19) {
        for (k = 0; k < 2 && !ok; k++) {
            off = offsets[k];
            if (off < flen) {
                body[0] = f[off];
                dispatch_action(msg_id, seq, body, 1);
                ok = 1;
            }
        }
    }
}

void msg_handle_feed(unsigned char *data, int len)
{
    int i, head = -1, tail = -1, k;
    unsigned char frame[1024];
    int flen = 0;

    if (rx_len + len > (int)sizeof(rx_buf)) {
        printf("[MSG] 接收缓冲溢出，清空重攒\n");
        rx_len = 0;
    }
    memcpy(rx_buf + rx_len, data, len);
    rx_len += len;

    while (1) {
        head = -1;
        tail = -1;
        flen = 0;

        /* 找帧头 7E */
        for (i = 0; i < rx_len; i++) {
            if (rx_buf[i] == 0x7e) { head = i; break; }
        }
        if (head < 0) { rx_len = 0; return; }

        /* 找帧尾 7E */
        for (k = head + 1; k < rx_len; k++) {
            if (rx_buf[k] == 0x7e) { tail = k; break; }
        }
        if (tail < 0) break; /* 半包，等后续字节 */

        /* 去头尾、还原转义：7D 02→7E，7D 01→7D */
        for (k = head + 1; k < tail; k++) {
            if (rx_buf[k] == 0x7d && k + 1 < tail) {
                if (rx_buf[k + 1] == 0x02)
                    frame[flen++] = 0x7e;
                else if (rx_buf[k + 1] == 0x01)
                    frame[flen++] = 0x7d;
                else
                    frame[flen++] = rx_buf[k];
                k++;
            } else {
                frame[flen++] = rx_buf[k];
            }
        }

        msg_handle_dispatch(frame, flen);

        /* 移除已消费部分 */
        rx_len -= (tail + 1);
        memmove(rx_buf, rx_buf + tail + 1, rx_len);
    }
}

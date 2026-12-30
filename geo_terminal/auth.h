#ifndef __AUTH_H__
#define __AUTH_H__

extern unsigned char g_card_uid[4];
extern unsigned char g_auth_code[3];

void auth_init(void);
/* 串口交互：提示并读取 3 位授权码后上报 0x0066 */
int auth_input_code_and_report(void);
/* 是否已读到有效队员卡 */
int auth_card_valid(void);
/* 用已读入的一行文本作为授权码，组 0x0066 上报 */
int auth_report_code(const char *line);

#endif

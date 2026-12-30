#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "gprs_uart_show.h"
#include "geo_state.h"
#include "auth.h"

unsigned char g_card_uid[4] = {0, 0, 0, 0};
unsigned char g_auth_code[3]  = {0, 0, 0};

#define AUTH_BODY_LEN 7

void auth_init(void)
{
    memset(g_card_uid, 0, sizeof(g_card_uid));
    memset(g_auth_code, 0, sizeof(g_auth_code));
    g_auth_ok = 0;
}

int auth_card_valid(void)
{
    int i;
    for (i = 0; i < 4; i++)
        if (g_card_uid[i] != 0)
            return 1;
    return 0;
}

int auth_report_code(const char *line)
{
    unsigned char body[AUTH_BODY_LEN];
    int i;

    memset(g_auth_code, 0, sizeof(g_auth_code));
    for (i = 0; i < 3; i++)
        g_auth_code[i] = (i < (int)strlen(line)) ? (unsigned char)line[i] : 0x00;

    memcpy(&body[0], g_card_uid, 4);
    memcpy(&body[4], g_auth_code, 3);

    /* 不在串口明文回显授权码，避免旁边人看到；只提示已录入 */
    printf("[AUTH] 卡号: %02X %02X %02X %02X  授权码: ***\n",
           g_card_uid[0], g_card_uid[1], g_card_uid[2], g_card_uid[3]);

    return net_send_frame(0x0066, AUTH_BODY_LEN, body);
}

int auth_input_code_and_report(void)
{
    char line[16] = {0};
    int len, i;

    if (!auth_card_valid()) {
        printf("[AUTH] 未读到队员卡，请先刷卡\n");
        return -1;
    }

    /* 跳过残留回车/空行，直到读到非空授权码，避免把空码当成有效输入上报 */
    while (1) {
        printf("请输入3位授权码: ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("[AUTH] 读取授权码失败\n");
            return -1;
        }
        len = strlen(line);
        for (i = 0; i < len; i++) {
            if (line[i] == '\n' || line[i] == '\r') {
                line[i] = '\0';
                break;
            }
        }
        if (line[0] != '\0')
            break;
        printf("[AUTH] 授权码为空，请重新输入\n");
    }

    return auth_report_code(line);
}

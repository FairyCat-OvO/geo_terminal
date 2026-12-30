#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include "auth.h"
#include "rfid.h"

static int rfid_fd = -1;

static int uid_is_zero(const unsigned char *uid)
{
    int i;
    for (i = 0; i < 4; i++)
        if (uid[i] != 0)
            return 0;
    return 1;
}

int rfid_open(void)
{
    rfid_fd = open(RFID_DEV, O_RDWR);
    if (rfid_fd < 0) {
        printf("[RFID] open %s error: %s\n", RFID_DEV, strerror(errno));
        return -1;
    }
    return rfid_fd;
}

int rfid_read_card(unsigned char *uid)
{
    int n;
    unsigned char tmp[4] = {0};

    if (rfid_fd < 0)
        return -1;

    n = read(rfid_fd, tmp, 4);
    if (n != 4)
        return -1;
    if (uid_is_zero(tmp))
        return -1;

    memcpy(uid, tmp, 4);
    return 4;
}

void *rfid_thread(void *arg)
{
    unsigned char cur[4] = {0};
    unsigned char prev[4] = {0};
    unsigned char last[4] = {0, 0, 0, 0};
    int got_prev = 0;

    (void)arg;

    if (rfid_open() < 0) {
        printf("[RFID] 设备打开失败，线程退出\n");
        return NULL;
    }

    while (1) {
        memset(cur, 0, sizeof(cur));
        if (rfid_read_card(cur) == 4) {
            /* 连续两次读到相同卡号才认定稳定，避免读到半截卡号 */
            if (got_prev && !memcmp(cur, prev, 4)) {
                if (memcmp(cur, last, 4) != 0) {
                    memcpy(last, cur, 4);
                    memcpy(g_card_uid, cur, 4);
                    printf("[RFID] 读到队员卡: %02X %02X %02X %02X\n",
                           cur[0], cur[1], cur[2], cur[3]);
                }
            }
            memcpy(prev, cur, 4);
            got_prev = 1;
        } else {
            got_prev = 0;
        }
        usleep(100 * 1000);
    }

    close(rfid_fd);
    rfid_fd = -1;
    return NULL;
}

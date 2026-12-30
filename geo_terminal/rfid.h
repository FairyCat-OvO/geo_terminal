#ifndef __RFID_H__
#define __RFID_H__

#define RFID_DEV "/dev/rfid_module0"

void *rfid_thread(void *arg);
int rfid_open(void);
int rfid_read_card(unsigned char *uid);

#endif

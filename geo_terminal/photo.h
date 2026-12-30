#ifndef __PHOTO_H__
#define __PHOTO_H__

/* 光电开关（光电门）采集：节点 /dev/light_E */
int photo_open(void);
void *photo_thread(void *arg);

#endif /* __PHOTO_H__ */

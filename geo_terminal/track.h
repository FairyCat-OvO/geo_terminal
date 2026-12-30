#ifndef __TRACK_H__
#define __TRACK_H__

/*
 * 上传历史路径（离线轨迹）：
 * 读取程序目录下预存的历史坐标文本文件，逐点按 0x0200 协议格式上报服务器，
 * 用于勘探路线 / 运输轨迹 / 巡查路线的回放展示。
 * filename:   历史坐标文件名；为 NULL 时用默认轨迹文件。
 * interval_ms: 相邻点上报间隔（毫秒）；为 NULL / 0 / 非法值时用内部默认 1500ms。
 * 返回：成功上报点数；失败返回 -1。
 */
int track_upload(const char *filename, const char *interval_ms);

#endif /* __TRACK_H__ */

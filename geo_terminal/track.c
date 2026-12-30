#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "gprs_uart_show.h"
#include "track.h"

#define DEFAULT_TRACK_FILE      "geotrack_shijiazhuang_beijing_tianjin_shanghai.txt"
#define TRACK_POINT_INTERVAL_MS 1500   /* 相邻轨迹点上报间隔（毫秒），可按演示节奏调整 */

/* 十进制度 -> DDMM.mmm（与 gps_report 坐标输入口径一致） */
static double deg_to_ddmm(double deg)
{
    int d = (int)deg;
    double m = (deg - d) * 60.0;
    return d * 100.0 + m;
}

int track_upload(const char *filename, const char *interval_ms)
{
    const char *path = (filename && filename[0]) ? filename : DEFAULT_TRACK_FILE;
    FILE *fp = fopen(path, "r");
    char line[160];
    int points = 0;
    long gap = atol(interval_ms);
    if (gap <= 0)
        gap = TRACK_POINT_INTERVAL_MS;   /* 缺省 / 非法间隔用默认值 */

    if (fp == NULL) {
        printf("[TRACK] 打不开轨迹文件: %s\n", path);
        return -1;
    }
    printf("[TRACK] 开始上传历史轨迹: %s（间隔 %ld ms）\n", path, gap);

    while (fgets(line, sizeof(line), fp) != NULL) {
        char date[8] = {0}, time[8] = {0};
        double lon, lat, elev, speed, mileage;
        int heading, sats;
        int yymmdd, hhmmss, hh, mm, ss;
        double utc_time;
        double lat_ddmm, lon_ddmm;

        /* 列: 日期 时间 经度 纬度 高程 速度 航向 卫星数 里程 */
        if (sscanf(line, "%7s %7s %lf %lf %lf %lf %d %d %lf",
                   date, time, &lon, &lat, &elev, &speed,
                   &heading, &sats, &mileage) != 9)
            continue;   /* 表头 / 空行 */

        yymmdd = atoi(date);
        hhmmss = atoi(time);
        hh = hhmmss / 10000;
        mm = (hhmmss / 100) % 100;
        ss = hhmmss % 100;

        /* 文件时间为北京时间，先转成 UTC；上报函数组帧时会再 +8 回到北京时 */
        hh -= 8;
        if (hh < 0) { hh += 24; yymmdd -= 1; }   /* 跨日简单回退（演示轨迹不跨日） */
        utc_time = hh * 10000.0 + mm * 100.0 + ss;

        lat_ddmm = deg_to_ddmm(lat);
        lon_ddmm = deg_to_ddmm(lon);

        Position_Frame_Report(lat_ddmm, lon_ddmm, yymmdd, utc_time);
        points++;
        printf("[TRACK] 点%d: %.6f, %.6f  时间%s\n", points, lat, lon, time);

        usleep(gap * 1000);
    }

    fclose(fp);
    printf("[TRACK] 轨迹上传完成，共 %d 个点\n", points);
    return points;
}

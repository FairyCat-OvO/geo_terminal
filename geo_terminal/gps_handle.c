#include "gprs_uart_show.h"
#include "geo_state.h"

static double g_rep_lat  = 0;
static double g_rep_lon  = 0;
static double g_rep_time = 0;
#define REPORT_DATE  261226

int gps_data_analysys(char gps_data_ansys[1024]);

/* GPS 采集线程：开启 GPS → 读 NMEA → 解析 → 周期上报 0x0200 */
void *gps_thread(void *arg)
{
	char gps_buf[128];
	char gps_data[1024];
	int nread, nwrite, gps_fd, at_fd;
	int ret, rep_cnt = 0;

	(void)arg;

	/* EC20 AT 口 ttyUSB2，下发 GPS 开关命令 */
	at_fd = gprs_tty_usb_open();
	tty_usb_set_1(at_fd);
	tcflush(at_fd, TCIOFLUSH);

	/* 开启 GPS（ERROR 则重试） */
	while (1) {
		nwrite = write(at_fd, GPS_START, strlen(GPS_START));
		if (nwrite == -1) {
			perror("fail to write GPS_START");
			sleep(1);
			continue;
		}
		sleep(1);
		nread = read(at_fd, gps_buf, sizeof(gps_buf));
		if (nread == -1) {
			perror("fail to read GPS_START");
			continue;
		}
		if (string_compare(gps_buf))
			break;
		else if (string_compare_error(gps_buf)) {
			write(at_fd, GPS_END, strlen(GPS_END));
			sleep(1);
			continue;
		}
	}

loop:
	if ((gps_fd = gps_tty_usb_open()) == -1)
		exit(EXIT_FAILURE);

	fcntl(gps_fd, F_SETFL, 0);
	tty_usb_set(gps_fd, 115200, 8, 1);
	tcflush(gps_fd, TCIOFLUSH);
	while (1) {
		if (isatty(gps_fd) == 0) {
			printf("errno %d: %s\n", errno, strerror(errno));
			tcflush(gps_fd, TCIOFLUSH);
			close(gps_fd);
			goto loop;
		}
		break;
	}

	while (1) {
loop1:
		nread = read(gps_fd, gps_data, sizeof(gps_data));
		if (nread == -1) {
			perror("fail to read gps data");
			sleep(1);
			continue;
		}

		ret = gps_data_analysys(gps_data);
		memset(gps_data, 0, sizeof(gps_data));

		/* 状态刚变化（舵机开/关、解锁/落锁、报警）：无论当前是否已定位，
		   都优先主动上报一帧 0x0200，用最近一次已知经纬度；
		   不能放在“未定位 continue”之后，否则未定位时状态永远报不上去。 */
		if (g_report_now) {
			g_report_now = 0;
			printf("[REPORT] 主动上报 0x0200  auth=%d door=%d lock=%d fan=%d alarm=%d fatigue=%d\n",
			       g_auth_ok, g_door_open, g_lock_open, g_fan_on, g_alarm, g_fatigue_drive);
			Position_Frame_Report(g_rep_lat, g_rep_lon, REPORT_DATE, g_rep_time);
		}

		if (ret == -1) {
			/* 未定位：静默等待，不往控制台打印，避免抢占授权码输入 */
			g_gps_fixed = 0;
			sleep(1);
			continue;
		}

		g_gps_fixed = 1;
		rep_cnt++;
		if (rep_cnt % 10 == 0) {
			Position_Frame_Report(g_rep_lat, g_rep_lon, REPORT_DATE, g_rep_time);
		}

		sleep(1);
	}

	return NULL;
}

int gps_data_analysys(char gps_data_ansys[1024])
{
	char *p = gps_data_ansys;
	char gps_data[128] = "0";
	char gps_gpgsv_data[128] = "0";
	char *pok;
	int i = 0;
	int j = 0;
	int l = 0;
	int k = 0;

	char hour[4] = "0";
	char min[4] = "0";
	char sec[4] = "0";
	while (*p != '\0')
	{
		if((*p == 'G')&&(*(p+1) == 'P')&&(*(p+2) == 'G')&&(*(p+3) == 'G')&&(*(p+4) == 'A')){
			while(*(p+i) != '\n')
			{
				gps_data[i] = *(p+i);
				i++;
			}
			break;
		}else{
			p++;
		}
	}
	i = 0;
	p = gps_data_ansys;
	while (*p != '\0')
	{
		if((*p == 'G')&&(*(p+1) == 'P')&&(*(p+2) == 'G')&&(*(p+3) == 'S')&&(*(p+4) == 'V')){
			while(*(p+i) != '\n')
			{
				gps_gpgsv_data[i] = *(p+i);
				i++;
			}
			break;
		}else{
			p++;
		}
	}
	char str[32][32];
	char str_gsv[32][32];

	memset (str,0,sizeof(str));
	memset (str_gsv,0,sizeof(str_gsv));

	while(gps_data[l]!='\0')
	{
		if((str[j][k++] = gps_data[l++]) != ',')
			continue;
		else{
			str[j][k-1] = '\0';
			j++;
			k = 0;
		}
	}
	l = 0;
	j = 0;
	k = 0;
	while(gps_gpgsv_data[l]!='\0')
	{
		if((str_gsv[j][k++] = gps_gpgsv_data[l++]) != ',')
			continue;
		else{
			str_gsv[j][k-1] = '\0';
			j++;
			k = 0;
		}
	}
	int state = atoi(str[6]);
	if (state == 0)
		return -1;

	switch (state)
	{
	case 0: strcpy(str[6],"未定位");break;
	case 1: strcpy(str[6],"非差分定位");break;
	case 2: strcpy(str[6],"差分定位");break;
	case 6: strcpy(str[6],"正在估值");break;
	default:break;
	}

	float x = atof(str[2])/100;
	float y = atof(str[4])/100;
	g_rep_lat  = atof(str[2]);
	g_rep_lon  = atof(str[4]);
	g_rep_time = atof(str[1]);

	hour[0] = str[1][0];
	hour[1] = str[1][1];
	min[0] = str[1][2];
	min[1] = str[1][3];
	sec[0] = str[1][4];
	sec[1] = str[1][5];
	int h = atoi(hour)+8;
	if (h >23)
		h-=24;
	memset(gps_data_ansys,0,sizeof(gps_data_ansys));
	sprintf(gps_data_ansys,"当前时间：%d:%s:%s\nGPS状态:%s\n当前纬度：%08f(%s)\n当前经度:%08f(%s)\n海拔高度:%s\n可视卫星总数：%s\n解算位置卫星数：%s\n"
		,h,min,sec,str[6],x,str[3],y,str[5],str[9],str_gsv[3],str[7]);

	return 0;
}

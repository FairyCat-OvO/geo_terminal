#include <string.h>
#include <stdio.h>
#include <math.h>
#include <time.h>
#include "gprs_uart_show.h"
#include "geo_state.h"

#define INTtoBCD(a) ( ((a)/10)*16 + (a)%10 )
#define BCDtoINT(i) ((((i & 0xf0) >> 4) * 10) + (i & 0x0f))

#define NET_FRAME_HEAD  0x7e	//网络祯头标志位
#define NET_FRAME_TAIL  0x7e	//网络祯尾标志位

unsigned char terminal_ID[6] = {0x09,0x11,0x11,0x22,0x22,0x12};

//GPS报警数据数据上报
int Position_Frame_Report(double Latitude, double Longitude, long UTC_Date, double UTC_Time);

//GPS数据封装
static int Send_To_Netcenter(int instruction, int data_len, unsigned char *data);

//时间装换函数
static long change_date_time(long UTC_Date);

//校验和算法
static unsigned char Xor_Checkout(unsigned char *pStr, int size);

//$GPRMC,063901.749,A,3802.3914,N,11429.9982,E,0.00,276.78,300911,,,A*6C
//$GPGGA,065411.732,3802.3709,N,11430.0397,E,1,07,1.6,284.9,M,-14.6,M,,0000*7A

#if 0
void main(void)
{
	Position_Frame(3802.3914, 11430.0397, 181024, 110801.112);
	return;
}
#endif

//位置报警信息汇报   0x0200
int Position_Frame_Report(double Latitude, double Longitude, long UTC_Date, double UTC_Time)
{
	int i, ret = 0;
	int data_len = 0;
	int D_lat, D_lon; 
	unsigned char lat[4]; //实际纬度：38.123456,扩大100万倍转换成十六进制进行传输
	unsigned char lon[4]; //实际经度：114.123456,扩大100万倍转换成十六进制进行传输
	unsigned char date[3];
	unsigned char t_bcd[3];	
	unsigned char mileage[4];
	long tmp;
	double mileage_calc = 0.0;
	
	unsigned char data[40] = {0};

	unsigned char gnss_data1[6] = {0,0,0,0,0,0};	//高程、速度、航向给0简化。
	unsigned char give_alarm_flag[8] = {0,0,0,0,0,0,0,0};
	unsigned int alarm_flag = 0;
	unsigned int status = 0x00000002;	/* bit1 定位 */

	if (g_alarm)         alarm_flag |= (1u << 15);	/* bit15 蜂鸣器 */
	if (g_fatigue_drive) alarm_flag |= (1u << 2);	/* bit2 疲劳驾驶 */
	/* bit22 样品箱门：后端“DOOR 门开超时”告警只认这一位（黑盒实测
	   bit26 仪器舱门 / bit27 岩芯箱锁均不落 DOOR 单）。仪器舱门或岩芯箱锁
	   任一处于开启时同步置位；全关后该位清零，后端自动解除 DOOR 告警。 */
	if (g_door_open || g_lock_open) status |= (1u << 22);
	if (g_fan_on)    status     |= (1u << 23);	/* bit23 风扇 */
	if (g_auth_ok)   status     |= (1u << 25);	/* bit25 准入通过 */
	if (g_door_open) status     |= (1u << 26);	/* bit26 仪器舱门 */
	if (g_lock_open) status     |= (1u << 27);	/* bit27 岩芯箱锁 */

	give_alarm_flag[0] = (alarm_flag >> 24) & 0xff;
	give_alarm_flag[1] = (alarm_flag >> 16) & 0xff;
	give_alarm_flag[2] = (alarm_flag >>  8) & 0xff;
	give_alarm_flag[3] =  alarm_flag        & 0xff;
	give_alarm_flag[4] = (status >> 24) & 0xff;
	give_alarm_flag[5] = (status >> 16) & 0xff;
	give_alarm_flag[6] = (status >>  8) & 0xff;
	give_alarm_flag[7] =  status        & 0xff;

	memcpy(&data[data_len], &(give_alarm_flag), 8);
	data_len += 8;

	/* 本后端实测口径：报警4字节+状态4字节后直接纬度/经度，
	   不另插 4 字节保留字段；多插后端会整帧丢弃、定位/轨迹都不更新。 */
	{
		int dd = (int)(Latitude/100);
		double mm = fmod(Latitude, 100.0);
		long lat_val = (long)((dd + mm/60.0)*1000000.0 + 0.5);
		lat[0] = (lat_val >> 24) & 0xff;
		lat[1] = (lat_val >> 16) & 0xff;
		lat[2] = (lat_val >>  8) & 0xff;
		lat[3] =  lat_val        & 0xff;
	}

	for(i=0; i<4; i++)
	{
		data[data_len++] = lat[i];		//纬度
	}
	{
		int dd = (int)(Longitude/100);
		double mm = fmod(Longitude, 100.0);
		long lon_val = (long)((dd + mm/60.0)*1000000.0 + 0.5);
		lon[0] = (lon_val >> 24) & 0xff;
		lon[1] = (lon_val >> 16) & 0xff;
		lon[2] = (lon_val >>  8) & 0xff;
		lon[3] =  lon_val        & 0xff;
	}

	for(i=0; i<4; i++)
	{
		data[data_len++] = lon[i];	//经度
	}

	memcpy(&data[data_len], &(gnss_data1), 6);
	data_len += 6;
  
	/* 时间填充：日期一律取板子当前 RTC 日期（不再用固定陈旧日期）；
	   时分秒优先用 GPS UTC 时间（+8 转北京），未定位（UTC_Time=0）时用 RTC 时间兜底。
	   固定陈旧日期会被后端判为过期帧，latest 状态字段不落库。 */
	time_t now;
	struct tm tm_now;
	time(&now);
	localtime_r(&now, &tm_now);

	date[0] = INTtoBCD(tm_now.tm_mday);          // 日
	date[1] = INTtoBCD(tm_now.tm_mon + 1);       // 月
	date[2] = INTtoBCD(tm_now.tm_year % 100);     // 年(后两位)

	if (UTC_Time > 0)
	{
		//UTC_time 063901.749
		tmp = (long)UTC_Time;
		t_bcd[0] = INTtoBCD((tmp/10000%100+8) % 24);//北京时间
		t_bcd[1] = INTtoBCD(tmp/100%100);
		t_bcd[2] = INTtoBCD(tmp%100);
	}
	else
	{
		t_bcd[0] = INTtoBCD(tm_now.tm_hour);           // 时
		t_bcd[1] = INTtoBCD(tm_now.tm_min);           // 分
		t_bcd[2] = INTtoBCD(tm_now.tm_sec);            // 秒
	}
	
	
	for(i=0; i<3; i++)
	{
		data[data_len++] = date[i];	//时间 年月日
	}
  
  
	for(i=0; i<3; i++)
	{
		data[data_len++] = t_bcd[i];	//时间 时分秒
	}
	
	data[data_len++] = 0x01;//附加信息 里程ID
	data[data_len++] = 0x04;//附加信息 里程 长度
	
	mileage[0] = (unsigned long)(mileage_calc/100)/256/256/256%256;
	mileage[1] = (unsigned long)(mileage_calc/100)/256/256%256;
	mileage[2] = (unsigned long)(mileage_calc/100)/256%256;
	mileage[3] = (unsigned long)(mileage_calc/100)%256;

	for(i=0; i<4; i++)
	{
		data[data_len++] = mileage[i];	//里程值
	}

	ret = Send_To_Netcenter(0x0200, data_len, data);

	return ret;
}

//utc时间转北京时间需要+8小时，跨日、跨月、跨年时候需要特殊处理。
//也可去掉转换，直接使用utc时间上报。
long change_date_time(long UTC_Date)
{
	unsigned char max_day[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};	
	unsigned int year, month, day;
	long UTC_Date1;
	
	year  = (UTC_Date%100) + 2000;
	month = UTC_Date/100%100;
	day   = UTC_Date/10000;

	if(month == 2)
	{
		if((year<3000) && (year>2000))
		{
			if(((year%4) == 0) && ((year%100) != 0))
			{
				max_day[1] = 29;	
			}
			else
			{
				if((year%400) == 0)
				{
					max_day[1] = 29;
				}
				else
				{
					max_day[1] = 28;
				}
			}
		}
	}		

	if(day == max_day[month - 1])
	{
		if(month == 12)
		{
			UTC_Date1 = year - 2000 + 10101;	 //year,month,day
		}
		else
		{
			UTC_Date1 = (month+1)*100 + year - 2000  + 10000;	//month,day
		}
	}
	else
	{
		UTC_Date1 += 10000;	//day
	}
	
	return UTC_Date1;
}	


//发送到网络
int Send_To_Netcenter(int instruction, int data_len, unsigned char *data)
{
	int i, j, ret= 0, len = 0, len1 = 0, Net_Send_Datalen;
	unsigned char Net_SendBuf[1000] = {0};//网络发送缓存
	unsigned char deststring[1003] = {0};
	unsigned char sendBuf[1003] = {0};
 	unsigned char temp[25] = {0};
	unsigned char message_len[2];
	unsigned char terminal_SIM[6];
	
	static int message_serial_number = 0;
	int message_bag_total_num = 0;
	int message_bag_num = 0;
	
	message_len[0] = (data_len/256%256)&(0x03);
	message_len[1] = data_len%256;
  
	sendBuf[0] = NET_FRAME_HEAD;//标志位
	sendBuf[1] = instruction>>8;   //消息ID   以下是消息头
	sendBuf[2] = instruction%256;  //消息ID
  
	memcpy(sendBuf+3,&message_len, 2);
	
	memcpy(&terminal_SIM, terminal_ID, 6);//两者一样
	memcpy(&sendBuf[5], terminal_SIM, 6);//终端手机号
	memcpy(&sendBuf[11], terminal_ID, 6);//终端ID
  

	message_serial_number++;//消息流水号每发送一次加一


	sendBuf[17] = message_serial_number/256%256;//消息流水号
    sendBuf[18] = message_serial_number%256;
  
	sendBuf[19] = message_bag_total_num/256%256; //消息包封装-消息总包数
	sendBuf[20] = message_bag_total_num%256;
  
	sendBuf[21] = message_bag_num/256%256;       //消息包封装-包序号
	sendBuf[22] = message_bag_num%256;//
  
	memcpy(&sendBuf[23], data, data_len);//消息体  48
	
	sendBuf[data_len+23] = Xor_Checkout(&sendBuf[1], data_len+23);//从消息头开始计算异或求校验
	sendBuf[data_len+24] = NET_FRAME_TAIL;//网络帧结尾 //共len+25个字节

 #if 0
	for(i=0; i<data_len+25; i++)
	{
		printf("%02X ", sendBuf[i]);
	}
	printf(" == 1转义前\r\n");
#endif
	
	//数据转义:
	Net_Send_Datalen = data_len + 25;
	memset(Net_SendBuf, 0, sizeof(Net_SendBuf));
	Net_SendBuf[0] = sendBuf[0];

	for(i=1,j=1; i<Net_Send_Datalen-1; i++)//除去头尾的网络串转义0x7e->0x7d 0x02; 0x7d->0x7d 0x01;
	{
		if(*(sendBuf+i) == 0x7e)
		{
			Net_SendBuf[j++] = 0x7d;
			Net_SendBuf[j++] = 0x02;
		} 
		else if(*(sendBuf+i) == 0x7d)
		{
			Net_SendBuf[j++] = 0x7d;
			Net_SendBuf[j++] = 0x01;
		}
		else
		{
			Net_SendBuf[j++] = *(sendBuf+i);
		}
	}

	Net_SendBuf[j++] = NET_FRAME_TAIL;//网络帧结尾
	Net_Send_Datalen = j;

	//车载定位数据
	printf("车载定位数据（十六进制）打印:\n");
	for(i=0; i<Net_Send_Datalen; i++) {
		printf("%02X ", Net_SendBuf[i]);
	}
	printf("\n");
	
	//数据上报
	ret = net_send_data(Net_SendBuf, Net_Send_Datalen);
	if (ret < 0)
		printf("[NET] 0x%04X 发送失败（socket 未连上或链路断开）\n", instruction);
	else
		printf("[NET] 0x%04X 已发送 %d 字节\n", instruction, ret);

	return ret < 0 ? -1 : 1;
}

/* 统一组包发送包装：供 auth/msg_handle 等模块按消息 ID 上报 */
int net_send_frame(int instruction, int data_len, unsigned char *data)
{
	return Send_To_Netcenter(instruction, data_len, data);
}

unsigned char Xor_Checkout(unsigned char *pStr, int size)
{
	int i;
	unsigned char x_or;
	
	x_or = *pStr;
	for(i=1; i<size ; i++)
	{
		x_or ^= *(pStr+i);	
	}
	return x_or;
}

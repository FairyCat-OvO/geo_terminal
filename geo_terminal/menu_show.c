#include "gprs_uart_show.h"

char phone_num[15];
char msg_content[256];

/*GPRS主界面显示*/

extern int  gprs_menu_show(void)
{
	int gprs_mode_num , a , b;
#if !DEBUG
	system("reset");	
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("# <1> . 短信测试                              #\n");
	printf("# <2> . 电话测试                              #\n");
	printf("# <3> . GPS功能测试                           #\n");
	printf("# <4> . 退出                                  #\n");
	printf("# 请选择您需要的功能,输入：1、2、3、4         #\n");
	printf("#>>>:");
	while(1)
	{
		scanf("%d", &a);
		getchar();
		if(a >= 1 && a <= 4)
		{
			gprs_mode_num = a;
			break;
		}
		else
		{
			printf("# 输入错误，请重新输入！                      #\n");
			printf("#                                             #\n");
			printf("#>>>:");
		}
	}

	return gprs_mode_num;
}



/*发短信功能测试菜单显示*/
extern int msg_menu_show(void)
{
	int msg_option , a;
#if !DEBUG
	system("reset");	
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("# <1> . 文本模式                              #\n");
	printf("# <2> . 返回上一级                            #\n");
	printf("# 请选择发送模式,输入：1、2                   #\n");
	printf("#>>>:");
	while(1)
	{
		scanf("%d" , &a);
		getchar();
		printf("#如果5S钟内界面没有跳转，请重新插入或复位模块。 #\n");
		if(a >= 1 && a<= 3)
		{
			msg_option = a;
			break;
		}
		else
		{
			printf("# 输入错误，请重新输入！                      #\n");
			printf("#                                             #\n");
			printf("#>>>:");
		}

	}
	return msg_option;
}




/*短信发送成功显示界面*/
extern void msg_send_success_show(void)
{
#if !DEBUG
	system("reset");	
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("#                                             #\n");
	printf("#               短信发送成功！                #\n");
	printf("#                                             #\n");
	printf("###############################################\n");
	sleep(3);
}




/*输入短信内容界面显示*/
extern char* msg_content_show(char msg_content[256])
{
	int ninput;
	char *q;
#if !DEBUG
	system("reset");	
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("#                                             #\n");
	printf("#          请输入您要发送的短信内容！         #\n");
	printf("#                                             #\n");
	printf("#>>>:");

	memset(msg_content, 0, sizeof(msg_content));
	ninput = scanf("%[^\n]" , msg_content);
	getchar();
	printf("# 请稍后...                                   #\n");
	q = msg_content;

	return q;
}




/*打电话功能测试菜单显示*/
extern char* phone_menu_show(char phone_num[12])
{
	char *p;
	int rxnum;
#if !DEBUG
	system("reset");	
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("#请输入对方电话号码，eg:155****9562           #\n");
	printf("#>>>:");
	while(1)
	{
		memset(phone_num , 0 , 12);
		rxnum = scanf("%s" , phone_num);
		getchar();
		sleep(2);	
		if(phone_num[0] != 49 || strlen(phone_num) != 11)
		{
			printf("# 输入错误，请重新输入！                      #\n");
			printf("#                                             #\n");
			printf("#>>>:");
		}
		else
		{
			break;
		}
	}
	p = phone_num;
	return p;
}



/*退出界面显示*/
extern int goodbye_menu_show(void)
{
#if !DEBUG
	system("reset");	
#endif
	printf("###############################################\n");
	printf("#                                             #\n");
	printf("#               感谢使用，再见！              #\n");
	printf("#                                             #\n");
	printf("#                    Wellcom to www.hqyj.dev  #\n");
	printf("###############################################\n");
	exit(1);
}



/*GPS复位提示菜单显示*/
extern void gps_reset_menu_show(void)
{
#if !DEBUG
	system("reset");
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("#                                             #\n");
	printf("#                请快速按复位键...            #\n");
	printf("#                                             #\n");
	printf("###############################################\n");

}


/*GPS串口设备文件选择菜单显示*/
extern unsigned char gps_uart_menu_show(void)
{
	unsigned char gps_file_num;
#if !DEBUG
	system("reset");
#endif
	printf("###############################################\n");
	printf("#         -----------------------------       #\n");
	printf("#         ***  FS_GPRS/GPS 模块测试 ***       #\n");
	printf("#         -----------------------------       #\n");
	printf("###############################################\n");
	printf("#                                             #\n");
	printf("# 请用USB线将GPS跟PC端连接，                  #\n");
	printf("# 并输入GPS设备文件号(eg:0,1,2...)            #\n");
	printf("#                                             #\n");
	printf("#>>>:");
	while(1)
	{
		gps_file_num = getchar();
		getchar();
		if(gps_file_num  < 48 || gps_file_num > 57)
		{
			printf("# 输入错误，请重新输入!                           #\n");
			printf("#                                                 #\n");
			printf("#>>>:");
		}
		else
		{
			break;
		}
	}
	return gps_file_num;
}


/*GPS数据显示菜单*/
extern void gps_data_show(char gps_data[1024], int second)
{
	int i;
	printf("\n");
	printf("-------------------------------------------------\n");
	printf("-  *  -     ***  GPS 采集数据显示  ***    -  *  -\n");
	printf("------                                     ------\n");
	printf("-  *  -          %ds后返回主页面          -  *  -\n", second);
	printf("-------------------------------------------------\n");

	for(i = 0; i < strlen(gps_data)+1; i++)
	{
		printf("%c", gps_data[i]);
	}
}
/*GPS未定位状态*/
extern int gps0_menu_show(void)
{
	printf("###############################################\n");
	printf("#                GPS 未定位                   #\n");
	printf("#          请稍等或将天线移至空旷地带         #\n");
	printf("###############################################\n");
	return 0;
}

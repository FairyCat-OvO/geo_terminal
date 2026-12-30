#include "gprs_uart_show.h"



/*打开GPRS设备文件函数*/

extern int gprs_tty_usb_open(void)
{
	int fd;
	printf("# Opening ttyUSB2 ...\n");
	while((fd = open("/dev/ttyUSB2" , O_RDWR | O_NOCTTY )) == -1)
	{
		sleep(1);
		printf("open ttyUSB2 error: %s\n" , strerror(errno));
	}

	return fd;
}
/*打开GPS设备文件函数*/
extern int gps_tty_usb_open(void)
{
	int fd;
	printf("# Opening ttyUSB1 ...\n");
	while((fd = open("/dev/ttyUSB1" , O_RDWR | O_NOCTTY | O_NONBLOCK)) == -1)
	{
		sleep(1);
		printf("open ttyUSB1 error: %s\n" , strerror(errno));
	}
	return fd;
}

extern void tty_usb_close(int fd)
{
	close(fd);
}
#if 1
/*波特率选择函数*/
extern int baud_choose(int baud)
{
	int baudrates;

	switch(baud){
	case 0: baudrates = B0; break;
	case 9600: baudrates = B9600; break;
	case 19200: baudrates = B19200; break;
	case 38400: baudrates = B38400; break;
	case 57600: baudrates = B57600; break;
	case 115200: baudrates = B115200; break;
	default : baudrates = -1;
	}

	return baudrates;
}

/*设备文件串口属性设置函数*/
extern int tty_usb_set(int fd, int baud, int size, int stop)
{
	int baudrates;
	int csx;
	struct termios old_attr, new_attr;

	tcgetattr(fd, &old_attr);
	new_attr = old_attr;

	if(-1 == (baudrates = baud_choose(baud))){
		printf("no baudrates you wanted, default option: 115200\n");
		baudrates = B115200;
	}

	cfsetispeed(&new_attr , baudrates);  //设置串口的输入/输出波特率。一般情况下输入和输出波特率相等的
	cfsetospeed(&new_attr , baudrates);
	new_attr.c_cflag |= (CLOCAL | CREAD);

	switch(size){
	case 5: csx = CS5; break;
	case 6: csx = CS6; break;
	case 7: csx = CS7; break;
	default : csx = CS8; break;
	}

	new_attr.c_cflag &= ~CSIZE;
	new_attr.c_cflag |= csx;
	new_attr.c_cflag &= ~CSTOPB;
	new_attr.c_cflag &= ~PARENB;
	new_attr.c_cflag &= ~CRTSCTS;
	new_attr.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
	new_attr.c_iflag |= (IXON | IXOFF | IXANY);
	new_attr.c_oflag &= ~OPOST;
	//	new_attr.c_cc[VMIN]  = LEN;
	//	new_attr.c_cc[VTIME] = 200; //2s

	if( -1 == tcsetattr(fd , TCSANOW , &new_attr)){   //激活配置
		perror("set ttyusbx error");
		exit(EXIT_FAILURE);
	}
	return 0;
}
#endif


extern int tty_usb_set_1(int fd)
{
	int baudrates;
	int csx;
	struct termios opt;

	tcgetattr(fd, &opt);
	cfsetispeed(&opt, B115200);
	cfsetospeed(&opt, B115200);

	opt.c_cflag |= (CLOCAL | CREAD);

	opt.c_cflag &= ~CSIZE;
	opt.c_cflag &= ~CRTSCTS;
	opt.c_cflag |= CS8;

	opt.c_iflag |= IGNPAR;
	opt.c_cflag &= ~CSTOPB;

	opt.c_oflag = 0;
	opt.c_lflag = 0;

	tcsetattr(fd, TCSANOW, &opt);
	
	return 0;

}

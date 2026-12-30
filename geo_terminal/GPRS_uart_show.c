#include "gprs_uart_show.h"

/* 在返回串里查找 "OK" */
extern int string_compare(char ch1[N])
{
	char *p;
	p = ch1;
	while (*p != '\0')
	{
		if ((*p == 'O') && ((*(p + 1)) == 'K'))
		{
			return 1;
		}
		else
		{
			p++;
		}
	}
	return 0;
}

/* 在返回串里查找 "ERR" */
extern int string_compare_error(char ch1[N])
{
	char *p;
	p = ch1;
	while (*p != '\0')
	{
		if ((*p == 'E') && ((*(p + 1)) == 'R') && ((*(p + 2)) == 'R'))
		{
			return 1;
		}
		else
		{
			p++;
		}
	}
	return 0;
}

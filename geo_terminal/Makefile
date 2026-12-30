CC=arm-none-linux-gnueabi-gcc
AFLAGS=-c -g -Wall

OBJS=main.o geo_state.o auth.o rfid.o servo.o alarm.o msg_handle.o GPRS_uart_show.o gprs_file_handle.o gps_handle.o menu_show.o net.o gps_report.o track.o led.o photo.o

geo_terminal :$(OBJS)
	$(CC) $(OBJS) -o geo_terminal -static -lm -pthread

%.o: %.c
	$(CC) $(AFLAGS) -o $@ $<

clean:
	rm -f *.o geo_terminal

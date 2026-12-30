#include "geo_state.h"

volatile int g_auth_ok  = 0;
volatile int g_door_open = 0;
volatile int g_lock_open = 0;
volatile int g_alarm    = 0;
volatile int g_fatigue_drive = 0;
volatile int g_fan_on   = 0;
volatile int g_servo_menu_request = 0;
volatile int g_report_now = 0;
volatile int g_net_online = 0;
volatile int g_gps_fixed  = 0;
volatile int g_boot       = 1;

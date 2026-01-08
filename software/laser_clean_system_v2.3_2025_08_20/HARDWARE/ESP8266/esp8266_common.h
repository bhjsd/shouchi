#ifndef __ESP8266_COMMON_H__
#define __ESP8266_COMMON_H__	 
#include "sys.h"

#define esp8266_PROCESS_RETURN_DATA 1

u8 esp12f_ap_tcp_server(void);
void esp12f_at_response(u8 mode);
u8* esp12f_check_cmd(char *str);
u8 esp12f_send_cmd(char *cmd,char *ack,u16 waittime);
u8 esp12f_quit_trans(void);
void esp12f_get_wanip(char* ipbuf);

#endif

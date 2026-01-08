#ifndef __LED_H
#define __LED_H
#include "sys.h"

#define LED_ON 		0
#define LED_OFF		1
//LED端口定义
#define LED_USR PAout(5)	// 用户LED

extern void LED_Init(void);//初始化		 				    
#endif

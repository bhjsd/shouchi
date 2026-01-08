#include "esp8266_common.h"
#include "usart2.h"
#include "string.h"  
#include "delay.h"
#include "timer.h"
#include "stdio.h"

//ESP8266模式设置
//设置WiFi模块为AP模式（说明：WiFi模块自建热点，手机端连接WiFi模块热点并设置手机端为TCP客户端模式）
char *CHECK		= "AT";														// 检查是否工作
char *RESTORE	= "AT+RESTORE";												// 恢复出厂设置
char *CWMODE    = "AT+CWMODE=2";											// 设置WiFi模块为AP模式（热点模式）
char *CIPMODE	= "AT+CIPMODE=0";											// 设置传输模式0，普通传输
char *RST       = "AT+RST";													// 重启生效
char *CWSAP     = "AT+CWSAP_CUR=\"laser_clean\",\"88888888\",1,3\r\n";  	// 设置WiFi模块的用户名和密码，通道号为1，加密方式是WPA_WPA2_PSK
char *CIPMUX    = "AT+CIPMUX=1"; 										    // 开启多连接
char *CIPSERVER = "AT+CIPSERVER=1,8086";   									// 开启Server，设置端口号
//char *CIPSEND   = "AT+CIPSEND=0,22"; 										// 设置发送指定长度的数据
char *CIPAP   	= "AT+CIPAP_CUR=\"192.168.4.1\""; 							 // 设置IP地址
//char *CIPTCP    = "AT+CIPSTART=%d,%s";

/*********************************************************
函数功能：将收到的AT指令应答数据返回给电脑串口
入口参数：无
函数返回：0-不清零USART2_RX_STA;
		  1-清零USART2_RX_STA;
备    注：无
*********************************************************/
void esp12f_at_response(u8 mode)
{
	if(USART2_RX_STA&0X8000)		//接收到一次数据了
	{ 
		USART2_RX_BUF[USART2_RX_STA&0X7FFF]=0;//添加结束符
//		printf("%s",USART2_RX_BUF);	//发送到串口
		if(mode)USART2_RX_STA=0;
	} 
}

/*********************************************************
函数功能：ESP-12F发送命令后,检测接收到的应答
入口参数：str:期待的应答结果
函数返回：0-没有得到期待的应答结果
		  其他-期待应答结果的位置(str的位置)
备    注：无
*********************************************************/
u8* esp12f_check_cmd(char *str)
{
	
	char *strx=0;
	if(USART2_RX_STA&0X8000)					// 接收到一次数据了
	{ 
		USART2_RX_BUF[USART2_RX_STA&0X7FFF]=0;	// 添加结束符
		strx=strstr((const char*)USART2_RX_BUF,(const char*)str);
	} 
	return (u8*)strx;
}

/*********************************************************
函数功能：向ESP-12F发送命令
入口参数：cmd:发送的命令字符串
		  ack:期待的应答结果,如果为空,则表示不需要等待应答
		  waittime:等待时间(单位:10ms)
函数返回：0-发送成功(得到了期待的应答结果)
		  1-发送失败
备    注：无
*********************************************************/
u8 esp12f_send_cmd(char *cmd,char *ack,u16 waittime)
{
	u8 res=0; 
	USART2_RX_STA=0;
	u2_printf("%s\r\n",cmd);	// 发送命令
	if(ack&&waittime)			// 需要等待应答
	{
		while(--waittime)		// 等待倒计时
		{
			delay_ms(10);
			if(USART2_RX_STA&0X8000)// 接收到期待的应答结果
			{
				if(esp12f_check_cmd(ack))
				{
					break;		// 得到有效数据 
				}
				USART2_RX_STA=0;
			} 
		}
		if(waittime==0)
			res=1; 
	}
	return res;
} 
/*********************************************************
函数功能：ESP-12F退出透传模式
入口参数：无
函数返回：0-退出成功；
		  1-退出失败；
备    注：无
*********************************************************/
u8 esp12f_quit_trans(void)
{
	while((USART2->SR&0X40)==0);			// 等待发送空
	USART2->DR='+';      
	delay_ms(15);							// 大于串口组帧时间(10ms)
	
	while((USART2->SR&0X40)==0);			// 等待发送空
	USART2->DR='+';      
	delay_ms(15);							// 大于串口组帧时间(10ms)
	
	while((USART2->SR&0X40)==0);			// 等待发送空
	USART2->DR='+';      
	delay_ms(500);							// 等待500ms
	
	return esp12f_send_cmd("AT","OK",20);	// 退出透传判断.
}

/*********************************************************
函数功能：ESP-12F创建TCP Server（AP模式）
入口参数：无
函数返回：无
备    注：无
*********************************************************/
u8 esp12f_ap_tcp_server(void)
{
	
	u8 res = 0;
	GPIO_InitTypeDef GPIO_InitStructure;
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1; 			// GPIOA0和GPIOA1初始化
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;					// 复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;				// 速度50MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; 					// 推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP; 					// 上拉
	GPIO_Init(GPIOA,&GPIO_InitStructure); 							// 初始化GPIOA2，和GPIOA3
	
	GPIO_SetBits(GPIOA, GPIO_Pin_0);
	// 复位
	GPIO_ResetBits(GPIOA, GPIO_Pin_1);
	delay_ms(500);
	GPIO_SetBits(GPIOA, GPIO_Pin_1);
	delay_ms(500);
	
	// 参数配置
	res = esp12f_send_cmd(CWMODE,"OK",200);   			// 设置WiFi模块为AP模式（热点模式）
//	res = esp12f_send_cmd(RST,"OK",200);   				// 重启生效	
//	delay_ms(1000);										// 延时2s等待模块重启
	
	res = esp12f_send_cmd(CIPMUX,"OK",200);   			// 设置是否开启多连接
	res = esp12f_send_cmd(CIPSERVER,"OK",200);   		// 开启Server模式，设置端口号
	res = esp12f_send_cmd(CWSAP,"OK",200);   			// 设置WiFi模块 AP模式 的用户名和密码
	res = esp12f_send_cmd(CIPAP,"OK",200);   			// 设置AP的IP
	
	return res;
}
/*********************************************************
函数功能：ESP-12F获取IP地址
入口参数：无
函数返回：IP地址输出缓存区
备    注：无
*********************************************************/
void esp12f_get_wanip(char* ipbuf)
{
	u8 *p,*p1;
	
	if(esp12f_send_cmd("AT+CIFSR","OK",50)) 	// 获取WAN IP地址失败
	{
		ipbuf[0]=0;
		return;
	}
	
	p = esp12f_check_cmd("\"");
	p1 = (u8*)strstr((const char*)(p+1),"\"");
	*p1 = 0;
	sprintf((char*)ipbuf,"%s",p+1);	
}


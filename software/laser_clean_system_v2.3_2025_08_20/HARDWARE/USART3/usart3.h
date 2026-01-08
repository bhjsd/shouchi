#ifndef __USART3_H
#define __USART3_H	 
#include "sys.h"  
#include "laser.h"

#define USART3_MAX_RECV_LEN		1500								// 最大接收缓存字节数
#define USART3_MAX_SEND_LEN		1500								// 最大发送缓存字节数
#define USART3_RX_EN 			1									// 0-失能接收;1-使能接收.
																										 
extern u8  USART3_RX_BUF[USART3_MAX_RECV_LEN]; 						// 接收缓冲,最大USART2_MAX_RECV_LEN字节
extern u8  USART3_TX_BUF[USART3_MAX_SEND_LEN]; 						// 发送缓冲,最大USART2_MAX_SEND_LEN字节
extern u16 USART3_RX_STA;   										// 接收数据状态
																										 
extern void usart3_init(u32 bound);										// 串口2初始化 
extern void u3_printf(char* fmt, ...);
extern void update_lcd(Clean_Mode_ParameterTypeDef clean_mode_parameter);
extern void update_lcd_page2(void);
extern u8 LCD_Data_Analysis(void);

extern void LCD_Enter_Init(void);
extern void LCD_Enter_Main(void);
extern void LCD_Sdcard_Error(void);
extern void LCD_Sdcard_OK(void);
extern void LCD_Parammode_Button_Enable(void);
extern void LCD_Parammode_Button_Disable(void);
#endif

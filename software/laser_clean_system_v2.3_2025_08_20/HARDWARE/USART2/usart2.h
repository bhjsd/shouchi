#ifndef __USART2_H
#define __USART2_H	 
#include "sys.h"  

#define USART2_MAX_RECV_LEN		1500								// 最大接收缓存字节数
#define USART2_MAX_SEND_LEN		1500								// 最大发送缓存字节数
#define USART2_RX_EN 			1									// 0-失能接收;1-使能接收.
																										 
extern u8  USART2_RX_BUF[USART2_MAX_RECV_LEN]; 						// 接收缓冲,最大USART2_MAX_RECV_LEN字节
extern u8  USART2_TX_BUF[USART2_MAX_SEND_LEN]; 						// 发送缓冲,最大USART2_MAX_SEND_LEN字节
extern u16 USART2_RX_STA;   										// 接收数据状态
																										 
extern void usart2_init(u32 bound);										// 串口2初始化 
extern void u2_printf(char* fmt, ...);
extern void Send_Bytes(USART_TypeDef *pUSARTx, char *puf, u8 len);
#endif

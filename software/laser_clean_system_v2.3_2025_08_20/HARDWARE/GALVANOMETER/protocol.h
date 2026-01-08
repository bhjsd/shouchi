#ifndef __PROTOCOL_H__
#define __PROTOCOL_H__
#include "sys.h"

//========================帧返回值===========================//
#define ANA_SUCCESS					0x00		// 校验成功
#define ANA_HEAD_ERROR				0x01		// 帧头错误
#define ANA_CRC_ERROR				0x02		// 校验错误
//========================数据帧固定字节===========================//
#define FRAME_HEAD					0xAA	// 固定帧头

#define SERVER_ADD					0x11	// ARM帧地址
#define CLIENT_ADD					0x22	// APP帧地址

// 功能字节
// ARM接收功能码
#define FUNCTION_CLEAN_MODE_SAVE	0x01	// 清洁模式功能字节：保存数据
#define FUNCTION_CLEAN_MODE_NO_SAVE	0x02	// 清洁模式功能字节：不保存数据
#define FUNCTION_PARAM_MODE			0x03	// 参数模式选择
#define FUNCTION_PARAM_MODE_REQ		0x04	// 请求MCU回传参数模式：串口屏请求，APP不需要

// ARM发送功能码
#define FUNCTION_PARAM_SEND			0x81	// 参数回传给上位机
#define FUNCTION_PARAM_MODE_APP		0x82	// 回传参数模式（主要用于发送给APP）

#define FUNCTION_CLEAN_MODE_DATA_LEN	26	// 清洁模式数据长度


//========================清洁模式数据===========================// 
#define MODE_0	0x80	// 自定义模式
#define MODE_1	0x81
#define MODE_2 	0x82
#define MODE_3	0x83
#define MODE_4 	0x84
#define MODE_5 	0x85
#define MODE_6 	0x86
#define MODE_7 	0x87
#define MODE_8 	0x88
#define MODE_9 	0x89



// 数据帧相关参数
typedef struct Data_Frame
{
	u8 head;						// 帧头
	u8 address;						// 帧地址
	u8 function;					// 功能字节
	u16 data_len;					// 数据长度，单位：byte
	u16 crc;						// 校验字节
}Data_FrameTypeDef;

extern Data_FrameTypeDef Data_Frame_Receive;
extern Data_FrameTypeDef Data_Frame_Send;

#endif

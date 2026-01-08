#include "esp_data_process.h"
#include "usart2.h"
#include "string.h"
#include "laser.h"
#include "delay.h"

// 数据帧参数结构体
Data_FrameTypeDef Data_Frame_Receive;
Data_FrameTypeDef Data_Frame_Send;

/*********************************************************
函数功能：ESP-12F接收的数据解析
入口参数：无
函数返回：0-数据解析成功
		  1-帧头有误
		  2-校验错误
备    注：APP传来的数据是高字节在前，低字节在后
*********************************************************/
// 查找数据所在起始索引
static u16 find_char_in_string(const char *str, char c) 
{
    const char *result = strchr(str, c);
    return (u16)(result - str);
}

u8 Esp12f_Data_Analysis(void)
{
	u8 res = ANA_SUCCESS;
	u16 crc = 0;
	u16 data_index = find_char_in_string((const char *)USART2_RX_BUF,(char)':') + 1;		// 去除前几个无用的字符，找到数据开始的索引
	u16 crc_start_index = 0;
	u16 i = 0;
	
	Data_Frame_Receive.head 	 = USART2_RX_BUF[data_index++];			// 帧头
	if(Data_Frame_Receive.head != FRAME_HEAD)							// 帧头发生错误，直接丢弃数据
	{
		res = ANA_HEAD_ERROR;
		return res;
	}
	Data_Frame_Receive.address   = USART2_RX_BUF[data_index++];			// 帧地址
	Data_Frame_Receive.function  = USART2_RX_BUF[data_index++];			// 功能字节
	Data_Frame_Receive.data_len  = USART2_RX_BUF[data_index++]<<8;		// 数据长度
	Data_Frame_Receive.data_len |= USART2_RX_BUF[data_index++];
	
	crc_start_index = data_index;
	
	// 根据功能字节解析数据
	
	// 1.正常清洁模式（保存和不保存）
	if(Data_Frame_Receive.function == FUNCTION_CLEAN_MODE_NO_SAVE || Data_Frame_Receive.function == FUNCTION_CLEAN_MODE_SAVE)
	{
		// 1
//	clean_mode_parameter.field_lens_choice = USART2_RX_BUF[data_index++]<<8;
//	clean_mode_parameter.field_lens_choice |= USART2_RX_BUF[data_index++];
		data_index+=2;
		// 2
		clean_mode_parameter.galva_speed = USART2_RX_BUF[data_index++]<<8;
		clean_mode_parameter.galva_speed |= USART2_RX_BUF[data_index++];
		// 3
		clean_mode_parameter.laser_frq = USART2_RX_BUF[data_index++]<<8;
		clean_mode_parameter.laser_frq |= USART2_RX_BUF[data_index++];
//		data_index+=2;
		// 4
		clean_mode_parameter.laser_power = USART2_RX_BUF[data_index++]<<8;
		clean_mode_parameter.laser_power |= USART2_RX_BUF[data_index++];
		// 5
		clean_mode_parameter.laser_pulse_width = USART2_RX_BUF[data_index++]<<8;
		clean_mode_parameter.laser_pulse_width |= USART2_RX_BUF[data_index++];
//	data_index+=2;
		// 6
//		clean_mode_parameter.fill_spacing = USART2_RX_BUF[data_index++]<<8;
//		clean_mode_parameter.fill_spacing |= USART2_RX_BUF[data_index++];
		data_index+=2;
		
		// 7
		clean_mode_parameter.fill_shape_choice = USART2_RX_BUF[data_index++]<<8;
		clean_mode_parameter.fill_shape_choice |= USART2_RX_BUF[data_index++];
		
		// 8
		clean_mode_parameter.shape_width = USART2_RX_BUF[data_index++]<<8;
		clean_mode_parameter.shape_width |= USART2_RX_BUF[data_index++];
		// 9
		clean_mode_parameter.shape_height = USART2_RX_BUF[data_index++]<<8;
		clean_mode_parameter.shape_height |= USART2_RX_BUF[data_index++];
		// 10
//	clean_mode_parameter.circle_outer_dia = USART2_RX_BUF[data_index++]<<8;
//	clean_mode_parameter.circle_outer_dia |= USART2_RX_BUF[data_index++];
		data_index+=2;
		// 11
//	clean_mode_parameter.circle_inner_dia = USART2_RX_BUF[data_index++]<<8;
//	clean_mode_parameter.circle_inner_dia |= USART2_RX_BUF[data_index++];
		data_index+=2;
		// 12
//	clean_mode_parameter.open_delay = USART2_RX_BUF[data_index++]<<8;
//	clean_mode_parameter.open_delay |= USART2_RX_BUF[data_index++];
		data_index+=2;
		// 13
//	clean_mode_parameter.close_delay = USART2_RX_BUF[data_index++]<<8;
//	clean_mode_parameter.close_delay |= USART2_RX_BUF[data_index++];
		data_index+=2;
	}
	else if(Data_Frame_Receive.function == FUNCTION_PARAM_MODE)	// 参数模式切换功能
	{
		clean_param_mode = USART2_RX_BUF[data_index++];
	}
	
	// 获取校验字节
	Data_Frame_Receive.crc = USART2_RX_BUF[data_index++]<<8;
	Data_Frame_Receive.crc |= USART2_RX_BUF[data_index++];
	
	// 计算校验字节
	for(i = 0; i < Data_Frame_Receive.data_len;i++)
	{
		crc += USART2_RX_BUF[crc_start_index + i];
	}
	
	// 比较校验字节是否一致
	if(crc != Data_Frame_Receive.crc)	// 校验字节错误
	{
		res = ANA_CRC_ERROR;
		return res;
	}
	
	return res;
}


/*********************************************************
函数功能：ESP-12F数据回传，更新上位机数据
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void Esp12f_Data_Send(void)
{
	char frame_data[33] = {0x00};	
	u8 index = 0;
	u16 crc_start_index = 0;
	u8 i = 0;
	
	Data_Frame_Send.head 	  = FRAME_HEAD;							// 帧头
	Data_Frame_Send.address   = CLIENT_ADD;							// 帧地址
	Data_Frame_Send.function  = FUNCTION_PARAM_SEND;				// 功能字节
	Data_Frame_Send.data_len  = FUNCTION_CLEAN_MODE_DATA_LEN;		// 数据长度
	Data_Frame_Send.crc = 0;
	
	// 保存数据到发送缓存
	frame_data[index++] = Data_Frame_Send.head;
	frame_data[index++] = Data_Frame_Send.address;
	frame_data[index++] = Data_Frame_Send.function;
	frame_data[index++] = (Data_Frame_Send.data_len>>8) & 0xff;
	frame_data[index++] = Data_Frame_Send.data_len & 0xff;
	
	crc_start_index = index;
	
	frame_data[index++] = (clean_mode_parameter.field_lens_choice>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.field_lens_choice & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.galva_speed>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.galva_speed & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.laser_frq>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.laser_frq & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.laser_power>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.laser_power & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.laser_pulse_width>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.laser_pulse_width & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.fill_spacing>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.fill_spacing & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.fill_shape_choice>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.fill_shape_choice & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.shape_width>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.shape_width & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.shape_height>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.shape_height & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.circle_outer_dia>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.circle_outer_dia & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.circle_inner_dia>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.circle_inner_dia & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.open_delay>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.open_delay & 0xff;
	
	frame_data[index++] = (clean_mode_parameter.close_delay>>8) & 0xff;
	frame_data[index++] = clean_mode_parameter.close_delay & 0xff;
	
	
	// 计算校验字节
	for(i = 0; i<Data_Frame_Send.data_len; i++)
	{
		Data_Frame_Send.crc += frame_data[crc_start_index + i];
	}
	
	frame_data[index++] = (Data_Frame_Send.crc>>8) & 0xff;
	frame_data[index] = Data_Frame_Send.crc & 0xff;
	
	u2_printf("AT+CIPSEND=0,%d\r\n",FUNCTION_CLEAN_MODE_DATA_LEN+7);	// 发送命令
	delay_ms(10);
	Send_Bytes(USART2, frame_data, FUNCTION_CLEAN_MODE_DATA_LEN+7);		// 发送数据
}

/*********************************************************
函数功能：ESP-12F参数模式数据回传
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void Esp12f_Param_Mode_Send(void)
{
	char frame_data[10] = {0x00};	
	u8 index = 0;
	u16 crc_start_index = 0;
	u8 i = 0;
	
	Data_Frame_Send.head 	  = FRAME_HEAD;							// 帧头
	Data_Frame_Send.address   = CLIENT_ADD;							// 帧地址
	Data_Frame_Send.function  = FUNCTION_PARAM_MODE_APP;			// 功能字节
	Data_Frame_Send.data_len  = 1;		// 数据长度
	Data_Frame_Send.crc = 0;
	
	// 保存数据到发送缓存
	frame_data[index++] = Data_Frame_Send.head;
	frame_data[index++] = Data_Frame_Send.address;
	frame_data[index++] = Data_Frame_Send.function;
	frame_data[index++] = (Data_Frame_Send.data_len>>8) & 0xff;
	frame_data[index++] = Data_Frame_Send.data_len & 0xff;
	
	crc_start_index = index;
	
	frame_data[index++] = clean_param_mode;
	
	
	// 计算校验字节
	for(i = 0; i<Data_Frame_Send.data_len; i++)
	{
		Data_Frame_Send.crc += frame_data[crc_start_index + i];
	}
	
	frame_data[index++] = (Data_Frame_Send.crc>>8) & 0xff;
	frame_data[index] = Data_Frame_Send.crc & 0xff;
	
	u2_printf("AT+CIPSEND=0,%d\r\n",FUNCTION_CLEAN_MODE_DATA_LEN+7);	// 发送命令
	delay_ms(10);
	Send_Bytes(USART2, frame_data, FUNCTION_CLEAN_MODE_DATA_LEN+7);		// 发送数据
}

#include "sdio_sdcard.h"
#include "string.h"	 
#include "sys.h"	 
#include "usart.h"	 
#include "laser.h"
#include "ff.h"
#include "string.h"
#include "stdlib.h"
#include "protocol.h"
#include "sdcard_process.h"
#include "exfuns.h"
#include "stmflash.h"

char file_buffer[128];
/*********************************************************
函数功能：sd卡文件校验，防止sd卡被格式化后无数据
入口参数：无
函数返回：0-数据校验失败；1-数据校验成功
备    注：无
*********************************************************/
u8 Sdcard_File_Check(void)
{
	FRESULT sd_res = FR_OK;	// sd卡操作返回值
	u16 check = 0;			// 获取校验字
	
	char *line;
	char *token;
	
	sd_res = f_open(file, CHECK_FILE_NAME, FA_READ);	// 打开文件
	
	sd_res = f_read(file,file_buffer, sizeof(file_buffer)-1, &br);	// 读取整个文件内容
	
	file_buffer[br] = '\0';		// 添加字符串结束符
	
	f_close(file);				// 关闭文件
	
	line = strtok(file_buffer, "\n\r");	// 处理Windows(\r\n)和Unix(\n)换行符
	
	// 数据获取并解析
	if(line != NULL)
	{
		// 获取校验数据
		if (strstr(line, "check") != NULL) 
		{
            // 找到冒号后的数字部分
            token = strchr(line, ':');
            
            if (token != NULL) 
			{
                // 跳过冒号字符
                token++;
                // 转换为整数
				check = atoi(token);
            }
        }
	}
	
	if(check == CHECK_WORD)
	{
		return 1;	// 校验成功
	}
	else
	{
		return 0;	// 校验失败
	}
}	

/*********************************************************
函数功能：根据文件名，从SD卡的文件中提取参数
入口参数：file_name-文件名
函数返回：无
备    注：无
*********************************************************/
static void Sdcard_File_Read_Txt(char* file_name)
{
	FRESULT sd_res = FR_OK;	// sd卡操作返回值
	
	char *line;
	char *token;
	
	sd_res = f_open(file, file_name, FA_READ);	// 打开文件
	
	sd_res = f_read(file,file_buffer, sizeof(file_buffer)-1, &br);	// 读取整个文件内容
	
	file_buffer[br] = '\0';		// 添加字符串结束符
	
	f_close(file);				// 关闭文件
	
	line = strtok(file_buffer, "\n\r");	// 处理Windows(\r\n)和Unix(\n)换行符
	
	// 数据获取并解析
	while(line != NULL)
	{
//		// 长度
//		if (strstr(line, "length") != NULL) 
//		{
//            // 找到冒号后的数字部分
//            token = strchr(line, ':');
//            
//            if (token != NULL) 
//			{
//                // 跳过冒号字符
//                token++;
//                // 转换为整数
//                clean_mode_parameter.shape_width = atoi(token);
//            }
//        }
//		
//		// 宽度
//		if (strstr(line, "width") != NULL) 
//		{
//            // 找到冒号后的数字部分
//            token = strchr(line, ':');
//            
//            if (token != NULL) 
//			{
//                // 跳过冒号字符
//                token++;
//                // 转换为整数
//                clean_mode_parameter.shape_height = atoi(token);
//            }
//        }
		
		// 频率
		if (strstr(line, "frq") != NULL) 
		{
            // 找到冒号后的数字部分
            token = strchr(line, ':');
            
            if (token != NULL) 
			{
                // 跳过冒号字符
                token++;
                // 转换为整数
                clean_mode_parameter.laser_frq = atoi(token);
            }
        }
		
		// 脉宽
		if (strstr(line, "pulse") != NULL) 
		{
            // 找到冒号后的数字部分
            token = strchr(line, ':');
            
            if (token != NULL) 
			{
                // 跳过冒号字符
                token++;
                // 转换为整数
                clean_mode_parameter.laser_pulse_width = atoi(token);
            }
        }
		
		// 速度
		if (strstr(line, "speed") != NULL) 
		{
            // 找到冒号后的数字部分
            token = strchr(line, ':');
            
            if (token != NULL) 
			{
                // 跳过冒号字符
                token++;
                // 转换为整数
                clean_mode_parameter.galva_speed = atoi(token);
            }
        }
		
		// 功率
		if (strstr(line, "power") != NULL) 
		{
            // 找到冒号后的数字部分
            token = strchr(line, ':');
            
            if (token != NULL) 
			{
                // 跳过冒号字符
                token++;
                // 转换为整数
                clean_mode_parameter.laser_power = atoi(token);
            }
        }
		
		// 获取下一行
		line = strtok(NULL, "\n\r");
	}
}

/*********************************************************
函数功能：通过clean_param_mode参数，打开对应的文件并解析
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void Sdcard_File_Read_Switch(void)
{
	switch(clean_param_mode)
	{
		case MODE_0:
			STMFLASH_Laser_Param_Read();	// 读取自定义参数
			break;
		case MODE_1:
			Sdcard_File_Read_Txt(FILE1_NAME);
			break;
		case MODE_2:
			Sdcard_File_Read_Txt(FILE2_NAME);
			break;
		case MODE_3:
			Sdcard_File_Read_Txt(FILE3_NAME);
			break;
		case MODE_4:
			Sdcard_File_Read_Txt(FILE4_NAME);
			break;
		case MODE_5:
			Sdcard_File_Read_Txt(FILE5_NAME);
			break;
		case MODE_6:
			Sdcard_File_Read_Txt(FILE6_NAME);
			break;
		case MODE_7:
			Sdcard_File_Read_Txt(FILE7_NAME);
			break;
		case MODE_8:
			Sdcard_File_Read_Txt(FILE8_NAME);
			break;
		case MODE_9:
			Sdcard_File_Read_Txt(FILE9_NAME);
			break;
		default:
			break;
	}
}

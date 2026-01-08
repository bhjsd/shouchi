/****************************************************
更新：
2024-12-22
1.添加客户端连接后，自动上传激光控制板数据，更新手机上位机显示；
2.添加参数保存功能：下位机接收到数据后，可选将参数保存到flash中；

2025-06-01
1.加入串口屏显示与数据回传功能

2025-06-11
1.将按钮控制变换成双击打开和单击关闭激光发射

2025-06-30
1.添加上频率与脉宽的调节功能

2025-08-20
1.添加SD卡及Fatfs相关代码，实现多个参数的保存和修改
2.优化代码，重复代码封装成函数
*****************************************************/

#include "sys.h"
#include "delay.h"
#include "usart.h"
#include "led.h"
#include "timer.h"
#include "usart2.h"
#include "usart3.h"
#include "esp8266_common.h"
#include "galvanometer.h"
#include "esp_data_process.h"
#include "laser.h"
#include "key.h"
#include "string.h"
#include "stmflash.h"
#include "sdio_sdcard.h"
#include "exfuns.h"
#include "ff.h"
#include "sdcard_process.h"
#include "malloc.h"	  

char esp12f_ip[30];										// WIFI IP地址

u16 galva_scan_speed = 10;								// 振镜扫描速度设置
u16 galva_scan_speed_count = 0;							// 振镜位置扫描计数器

u8 laser_enable = 0;									// 激光器使能标志
u8 track_enable = 0;									// 轨迹使能标志

/***********************************************************************主函数***********************************************************************/
int main(void)
{ 
	u8 cnt = 0;											// sd卡初始化失败次数记录
	u8 sdcard_init_error = 0;							// sd卡初始化失败标志，0-成功，1-失败
	u8 connect_flag = 1;								// 当前接收到的数据是否是客户端接入的标志
	u16 rx_len = 0;	
//	u8 laser_open_or_close = 0;           				// 激光打开/关闭
	u8 res_data_process = ANA_SUCCESS;					// 数据解析返回结果
	u8 sd_res=0;										// 用于获取SD卡初始化时的返回值
//	u32 total,free;										// 用于获取SD卡的总容量和剩余容量
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2); 	// 设置系统中断优先级分组2
	delay_init(168);  									// 初始化延时函数
		
	LED_Init();											// LED初始化
	LED_USR = LED_ON;
	KEY_Init();											// 按键初始化
	
	TIM2_Int_Init(10000-1,84-1);						// TIMER2初始化：定时器时钟84M，分频系数84，所以84M/84=1Mhz的计数频率，计数10000次为10ms    	
 	TIM3_Int_Init(10-1,84-1);							// TIMER3初始化：定时器时钟84M，分频系数84，所以84M/84=1Mhz的计数频率，计数10次为10us    	
		
	Galva_GPIO_Init();									// 振镜控制引脚初始化（软件模拟XY2-100协议）
	Galva_Param_Init();									// 振镜相关参数初始化
	
	uart_init(115200);									// 调试串口初始化，实际未引出，此处主要用于fatfs中的printf
	usart3_init(115200);								// 串口屏的串口通信（包含TIMER6初始化）
	LCD_Enter_Init();									// 保证串口屏进入初始化等待界面
	
	usart2_init(115200);								// ESP-12F串口通信（包含TIMER7初始化）
	esp12f_ap_tcp_server();								// ESP-12F AP模式 TCP Server初始化
	esp12f_get_wanip(esp12f_ip);						// 获取IP地址
	
	my_mem_init(SRAMIN);			// 初始化内部内存池 
	while(SD_Init())				// 初始化SD卡
	{
		LCD_Sdcard_Error();			// HMI显示sd卡初始化错误
		delay_ms(200);
		cnt++;
		if(cnt >= 10)				// 如果连续10次初始化均失败，则标记初始化失败
		{
			sdcard_init_error = 1;
			break;
		}
	}
	
	if(0 == sdcard_init_error)		// 只有初始化成功才执行以下代码
	{
		LCD_Sdcard_OK();
	
		exfuns_init();							// 为fatfs相关变量申请内存				 
		sd_res=f_mount(fs[0],"0:",1); 			// 挂载SD卡 
		if(sd_res ==FR_NO_FILESYSTEM)			// FAT文件系统错误,重新格式化
		{
			sd_res=f_mkfs("0:",0,0);// 格式化FLASH,1,盘符;1,不需要引导区,8个扇区为1个簇
			if(sd_res==0)
			{
				
			}
			else 
			{
				
			}
			delay_ms(500);
		}
		
		if(0 == Sdcard_File_Check())	// sd卡数据校验，防止意外格式化无数据
		{
			LCD_Sdcard_Error();
			sdcard_init_error = 1;		// 若校验错误，再次将初始化标记为失败
		}
	}
	
//	while(exf_getfree("0",&total,&free))	//得到SD卡的总容量和剩余容量
//	{
//		delay_ms(200);	
//	}	
	
	STMFLASH_Read(FLASH_SAVE_ADDR,(u32*)datatemp,SAVE_SIZE);	// 读取flash中的数据，判断是否有效
	if(datatemp[0] == SAVE_FLAG)	// 如果已经存入了参数，就直接读取
	{
		STMFLASH_Laser_Param_Read();
	}
	else	// 如果没有存入，则写入默认参数
	{
		Laser_Clean_Mode_Param_Init();	// 初始化激光器相关参数
		STMFLASH_Laser_Param_Save();	// 保存参数
	}
	
	update_lcd(clean_mode_parameter);	// 更新串口屏界面
	
	Laser_Control_Init(LASER_FM_TIMER_PSR, LASER_FM_TIMER_COUNT_FRQ/clean_mode_parameter.laser_frq);	// 初始化激光器相关引脚
	
	Laser_Param_Set();	// 参数首次初始化配置
	
	laser_enable = 0;	// 激光使能标志清0
	
	// 振镜复位，指向中心
	Send_xy2_Frame(X_DATA_CENTER, Y_DATA_CENTER, XY2_100_OutputStructure.x_ctrl, XY2_100_OutputStructure.y_ctrl);
	
	if(1 == sdcard_init_error)	// 若SD卡初始化失败，则不显示参数模式设置按钮
	{
		LCD_Parammode_Button_Disable();
	}
	else
	{
		LCD_Parammode_Button_Enable();
	}
	LCD_Enter_Main();	// 串口屏进入主界面
	
	while(1)
	{	
		// 接收到一次数据
		if(0 == track_enable)	// 确保未运行时解析数据，防止激光器运行时，数据发生修改
		{
			// 接收到APP发送的数据
			if(USART2_RX_STA&0X8000)					
			{ 
				rx_len = USART2_RX_STA & 0X7FFF;			// 得到本次接收到的数据长度 
				USART2_RX_BUF[rx_len] = 0x00;				// 添加结束符 
				
				// 通过比较前N个字符，判断此次APP响应的报文是否是连接响应
				connect_flag = strncmp("CONNECT", (const char*)(USART2_RX_BUF+2), 7);
				if(0 == connect_flag)	// 前N个字符相等，即有客户端连接
				{
					connect_flag = 1;
					Esp12f_Param_Mode_Send();				// 回传参数模式给手机APP
					delay_ms(200);
					Esp12f_Data_Send();	// 回传数据给手机APP
				}
				else	// 若是正常发送数据，进行数据解析
				{
					res_data_process = Esp12f_Data_Analysis();	// 数据解析，并返回解析结果：0-解析成功
					
					switch(res_data_process)	// 判断解析结果
					{
						case ANA_SUCCESS:
							{
								switch(Data_Frame_Receive.function)
								{
									case FUNCTION_CLEAN_MODE_NO_SAVE:
									case FUNCTION_CLEAN_MODE_SAVE:
										galva_scan_speed = Laser_Param_Set();	// 设置参数，并返回扫描速度
									
										if(Data_Frame_Receive.function == FUNCTION_CLEAN_MODE_SAVE)	// 需要保存数据
										{
											STMFLASH_Laser_Param_Save();
										}
										
										update_lcd(clean_mode_parameter);			// 更新串口屏界面
										break;
									case FUNCTION_PARAM_MODE:
										if(0 == sdcard_init_error)					// 只有sd卡正常才执行
										{
											Sdcard_File_Read_Switch();				// 根据接收到的清洁模式，从sd卡对应文件中获取参数
											galva_scan_speed = Laser_Param_Set();	// 设置参数，并返回扫描速度
											update_lcd(clean_mode_parameter);		// 更新串口屏界面
											Esp12f_Data_Send();	// 回传数据给手机APP
										}
										break;
									default:
										break;
								}
							}
							break;
		//				case ANA_HEAD_ERROR:
		//					esp12f_send_cmd("AT+CIPSEND=0,10","OK",20);
		//					u2_printf("head_error");
		//					break;
		//				case ANA_CRC_ERROR:
		//					esp12f_send_cmd("AT+CIPSEND=0,9","OK",20);
		//					u2_printf("crc_error");
		//					break;
						default:
							break;
					}
				}
				USART2_RX_STA = 0;							// 清空接收标志
			}	
			
			// 接收到串口屏发送的数据
			if(USART3_RX_STA&0X8000)					
			{ 
				rx_len = USART3_RX_STA & 0X7FFF;			// 得到本次接收到的数据长度
				USART3_RX_BUF[rx_len] = 0x00;				// 添加结束符 
				
				res_data_process = LCD_Data_Analysis();		// 解析数据
				
				switch(res_data_process)
				{
					case ANA_SUCCESS:
						{
							switch(Data_Frame_Receive.function)
							{
								case FUNCTION_CLEAN_MODE_NO_SAVE:
								case FUNCTION_CLEAN_MODE_SAVE:
									galva_scan_speed = Laser_Param_Set();	// 设置参数，并返回扫描速度
								
									if(Data_Frame_Receive.function == FUNCTION_CLEAN_MODE_SAVE)	// 需要保存数据
									{
										STMFLASH_Laser_Param_Save();
									}
								
									Esp12f_Data_Send();	// 回传数据给手机APP
									break;
								case FUNCTION_PARAM_MODE:
									if(0 == sdcard_init_error)					// 只有sd卡正常才执行
									{
										Sdcard_File_Read_Switch();				// 根据接收到的清洁模式，从sd卡对应文件中获取参数
										galva_scan_speed = Laser_Param_Set();	// 设置参数，并返回扫描速度
										update_lcd(clean_mode_parameter);		// 更新串口屏界面
										Esp12f_Param_Mode_Send();				// 回传参数模式给手机APP
										delay_ms(200);
										Esp12f_Data_Send();						// 回传数据给手机APP
									}
									break;
								case FUNCTION_PARAM_MODE_REQ:
									update_lcd_page2();		// 更新page2界面：参数模式选择
									break;
								default:
									break;
							}
						}
						break;
	//				case ANA_HEAD_ERROR:
	//					esp12f_send_cmd("AT+CIPSEND=0,10","OK",20);
	//					u2_printf("head_error");
	//					break;
	//				case ANA_CRC_ERROR:
	//					esp12f_send_cmd("AT+CIPSEND=0,9","OK",20);
	//					u2_printf("crc_error");
	//					break;
					default:
						break;
				}
				USART3_RX_STA = 0;							// 清空接收标志
			}				
		}
		
		if(doubleClickFlag == 1)	// 检测到按钮双击
		{
			if(laser_enable == 0)	
			{
				laser_enable = 1;	// 使能激光发射
			}
			
			if(track_enable == 0)
			{
				track_enable = 1;			// 激光器已开启，使能轨迹
				Laser_Open();
				/*****此处可以添加延时：开光延时*****/
				TIM_Cmd(TIM3,ENABLE);		// 开启定时器，即开启轨迹扫描
				TIM_GenerateEvent(TIM3, TIM_EventSource_Update);	// 手动触发更新中断，立即进行轨迹扫描
			}
		}
		else if(doubleClickFlag == 0)	// 检测到按钮释放
		{
			if(track_enable == 1 && laser_enable == 1)
			{
				Laser_Close();				// 激光器关闭
				laser_enable = 0;			// 失能激光器
				track_enable = 0;			// 失能轨迹
				
				galva_scan_speed_count = galva_scan_speed-1;	// 下次开启将直接设置位置
				Galva_Param_Reset(); 		// 参数复位
				TIM_Cmd(TIM3,DISABLE);		// 关闭定时器
				Send_xy2_Frame(X_DATA_CENTER, Y_DATA_CENTER, XY2_100_OutputStructure.x_ctrl, XY2_100_OutputStructure.y_ctrl);	// 晶振复位，指向中心
			}
		}
		
		// 指示灯闪烁
		if(track_enable == 1)	// 轨迹已使能
			LED_USR = LED_ON;	// 开灯
		else
			LED_USR = LED_OFF;	// 关灯
	}
}

/***********************************************************************定时器实现***********************************************************************/
// 定时器2中断服务函数，用于按键扫描，10ms扫描一次
void TIM2_IRQHandler(void) {
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
        Button_Scan();
    }
}

//定时器3中断服务函数，用于轨迹扫描，定时更新激光位置
void TIM3_IRQHandler(void)
{
	u8 track_res = 0;
	if(TIM_GetITStatus(TIM3,TIM_IT_Update)==SET) 	// 溢出中断
	{
		galva_scan_speed_count++;
		if(galva_scan_speed_count >= galva_scan_speed)
		{
			galva_scan_speed_count = 0;
			
			// 计算实时轨迹和坐标位置
			if(track_enable == 1)	// 确保激光器启动后再进行轨迹
			{
				// 轨迹选择
				switch(Fill_And_TrackStructure.fill_shape)
				{
					case FILL_LINE_INDEX: 		// 线形
						// 线形轨迹设置
						track_res = Line_Fill(0, 0, Fill_And_TrackStructure.rec_track_width);
						break;
					case FILL_RECTANGEL_INDEX: 	// 矩形
						track_res = Rectangle_Fill(0, 0, Fill_And_TrackStructure.rec_track_width, Fill_And_TrackStructure.rec_track_height);
						break;
					case FILL_CIRCLE_INDEX:		// 圆形
						track_res = Circle_Fill(0, 0, Fill_And_TrackStructure.rec_track_width);
						break;
					case FILL_ELLIPSE_INDEX:	// 椭圆形
						track_res = Ellipse_Fill(0, 0, Fill_And_TrackStructure.rec_track_width, Fill_And_TrackStructure.rec_track_height);
						break;
					case FILL_EIGHT_INDEX:		// 8字形
						track_res = Eight_Fill(0, 0, Fill_And_TrackStructure.rec_track_width, Fill_And_TrackStructure.rec_track_height);
						break;
//					case FILL_HELIX_INDEX:
//						break;
//					case FILL_SPIRAL_CIRCLE_INDEX:
//						break;
//					case FILL_PARA_INTERSECTION_INDEX:
//						break;
					default:
						break;
				}
				
				// 振镜控制信号最终输出
				Send_xy2_Frame(XY2_100_OutputStructure.x_data, XY2_100_OutputStructure.y_data, 
							   XY2_100_OutputStructure.x_ctrl, XY2_100_OutputStructure.y_ctrl);
								
				// 一次轨迹循环结束，从头开始
				if(track_res == 1)	
				{
					Galva_Param_Reset(); 		// 参数复位
				}
			}
		}
	}
	TIM_ClearITPendingBit(TIM3,TIM_IT_Update);  	// 清除中断标志位
}

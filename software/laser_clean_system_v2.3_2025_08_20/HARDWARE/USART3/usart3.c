#include "delay.h"
#include "usart3.h"
#include "stdarg.h"	 	 
#include "stdio.h"	 	 
#include "string.h"	 
#include "timer.h"
#include "laser.h"
#include "esp_data_process.h"
//串口发送缓存区 	
__align(8) u8 USART3_TX_BUF[USART3_MAX_SEND_LEN]; 				//发送缓冲,最大USART3_MAX_SEND_LEN字节
#ifdef USART3_RX_EN   											//如果使能了接收   	  
//串口接收缓存区 	
u8 USART3_RX_BUF[USART3_MAX_RECV_LEN]; 							//接收缓冲,最大USART3_MAX_RECV_LEN个字节.

// 通过判断接收连续2个字符之间的时间差不大于100ms来决定是不是一次连续的数据.
// 如果2个字符接收间隔超过100ms,则认为不是1次连续数据.也就是超过100ms没有接收到
// 任何数据,则表示此次接收完毕.
// 接收到的数据状态
// [15]:0,没有接收到数据;1,接收到了一批数据.
// [14:0]:接收到的数据长度
u16 USART3_RX_STA=0;   	 
void USART3_IRQHandler(void)
{
	u8 res;	    
	if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)//接收到数据
	{	 
 
		res = USART_ReceiveData(USART3);		
		if((USART3_RX_STA&(1<<15))==0)					// 接收完的一批数据,还没有被处理,则不再接收其他数据
		{ 
			if(USART3_RX_STA<USART3_MAX_RECV_LEN)		// 还可以接收数据
			{
				TIM_SetCounter(TIM6,0);					// 计数器清空        				 
				if(USART3_RX_STA==0)		
					TIM_Cmd(TIM6, ENABLE);  			// 使能定时器6
				USART3_RX_BUF[USART3_RX_STA++]=res;		// 记录接收到的值	 
			}else 
			{
				USART3_RX_STA|=1<<15;					// 强制标记接收完成
			} 
		}  	
	}										 
}  
#endif	


//初始化IO 串口3
//bound:波特率	  
void usart3_init(u32 bound)
{  
	NVIC_InitTypeDef NVIC_InitStructure;
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;

	
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC,ENABLE); 			// 使能GPIOC时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3,ENABLE);			// 时钟

 	USART_DeInit(USART3);  											// 复位串口3
	
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource10,GPIO_AF_USART3); 		// GPIOC10复用为USART3
	GPIO_PinAFConfig(GPIOC,GPIO_PinSource11,GPIO_AF_USART3); 		// GPIOC11复用为USART3	
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11; 		// GPIOC10和GPIOC11初始化
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;					// 复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;				// 速度50MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP; 					// 推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP; 					// 上拉
	GPIO_Init(GPIOC,&GPIO_InitStructure); 							// 初始化GPIOA2，和GPIOA3
	
	USART_InitStructure.USART_BaudRate = bound;						// 波特率 
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;		// 字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;			// 一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;				// 无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;// 无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	// 收发模式
  
	USART_Init(USART3, &USART_InitStructure); 						// 初始化串口3
 
	USART_Cmd(USART3, ENABLE);               						// 使能串口 
	
	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);					// 开启中断   
	
	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1; 		// 抢占优先级4
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;				// 子优先级3
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;					// IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);									// 根据指定的参数初始化VIC寄存器
	
	TIM6_Int_Init(1000-1,8400-1);									//100ms中断
	USART3_RX_STA=0;												//清零
	TIM_Cmd(TIM6, DISABLE); 										//关闭定时器6
}

//串口3,printf 函数
//确保一次发送数据不超过USART3_MAX_SEND_LEN字节
void u3_printf(char* fmt,...)  
{  
	u16 i,j;
	va_list ap;
	va_start(ap,fmt);
	vsprintf((char*)USART3_TX_BUF,fmt,ap);
	va_end(ap);
	i=strlen((const char*)USART3_TX_BUF);								// 此次发送数据的长度
	for(j=0;j<i;j++)//循环发送数据
	{
		while(USART_GetFlagStatus(USART3,USART_FLAG_TC)==RESET);  		// 等待上次传输完成 
		USART_SendData(USART3,(uint8_t)USART3_TX_BUF[j]); 	 			// 发送数据到串口3
	}
}

/*********************************************************
函数功能：更新串口屏当前界面
入口参数：clean_mode_parameter-需要修改的参数结构体
函数返回：无
备    注：串口屏传来的数据是低字节在前，高字节在后。未使用校验字节
*********************************************************/
void update_lcd(Clean_Mode_ParameterTypeDef clean_mode_parameter)
{
	char send_buf[40];
	u8 i=0;
	// 修改串口屏形状选择
	for(i=0; i<5; i++)
	{
		if(clean_mode_parameter.fill_shape_choice == (i+1))
		{
			sprintf(send_buf,"page1.bt%d.val=1\xff\xff\xff", i);
			u3_printf(send_buf);
			// 修改全局变量形状的参数
			sprintf(send_buf,"page1_shape=%d\xff\xff\xff", i+11);	// 此处的+11需要根据串口屏控件的ID进行对应修改
			u3_printf(send_buf);
		}
		else
		{
			sprintf(send_buf,"page1.bt%d.val=0\xff\xff\xff", i);
			u3_printf(send_buf);
		}
	}
	
	// 修改长度和宽度参数
	sprintf(send_buf,"page1.n2.val=%d\xff\xff\xff",clean_mode_parameter.shape_width);
	u3_printf(send_buf);
	sprintf(send_buf,"page1.n3.val=%d\xff\xff\xff",clean_mode_parameter.shape_height);
	u3_printf(send_buf);
	
	// 修改频率和脉宽参数
	sprintf(send_buf,"page1.n4.val=%d\xff\xff\xff",clean_mode_parameter.laser_frq);
	u3_printf(send_buf);
	sprintf(send_buf,"page1.n5.val=%d\xff\xff\xff",clean_mode_parameter.laser_pulse_width);
	u3_printf(send_buf);
	
	// 修改速度参数
	sprintf(send_buf,"page1.h0.val=%d\xff\xff\xff",clean_mode_parameter.galva_speed);
	u3_printf(send_buf);
	sprintf(send_buf,"page1.n0.val=%d\xff\xff\xff",clean_mode_parameter.galva_speed);
	u3_printf(send_buf);
	
	// 修改功率参数
	sprintf(send_buf,"page1.h1.val=%d\xff\xff\xff",clean_mode_parameter.laser_power);
	u3_printf(send_buf);
	sprintf(send_buf,"page1.n1.val=%d\xff\xff\xff",clean_mode_parameter.laser_power);
	u3_printf(send_buf);
	
	// 修改参数模式
	for(i=0; i<5; i++)
	{
		if((clean_param_mode-0x80) == i)
		{
			sprintf(send_buf,"page2.bt%d.val=1\xff\xff\xff", i);
			u3_printf(send_buf);
			// 修改全局变量参数模式的值
			sprintf(send_buf,"page2_param=%d\xff\xff\xff", i+2);	// 此处的+2需要根据串口屏控件的ID进行对应修改
			u3_printf(send_buf);
		}
		else
		{
			sprintf(send_buf,"page2.bt%d.val=0\xff\xff\xff", i);
			u3_printf(send_buf);
		}
	}
}

/*********************************************************
函数功能：更新串口屏当前界面
入口参数：clean_mode_parameter-需要修改的参数结构体
函数返回：无
备    注：串口屏传来的数据是低字节在前，高字节在后。未使用校验字节
*********************************************************/
void update_lcd_page2(void)
{
	char send_buf[40];
	u8 i=0;
	
	// 修改参数模式
	for(i=0; i<10; i++)
	{
		if((clean_param_mode-0x80) == i)
		{
			sprintf(send_buf,"page2.bt%d.val=1\xff\xff\xff", i);
			u3_printf(send_buf);
			// 修改全局变量参数模式的值
			sprintf(send_buf,"page2_param=%d\xff\xff\xff", i+4);	// 此处的+2需要根据串口屏控件的ID进行对应修改
			u3_printf(send_buf);
		}
		else
		{
			sprintf(send_buf,"page2.bt%d.val=0\xff\xff\xff", i);
			u3_printf(send_buf);
		}
	}
}


/*********************************************************
函数功能：串口屏数据解析
入口参数：无
函数返回：0-数据解析成功
		  1-帧头有误
备    注：串口屏传来的数据是低字节在前，高字节在后。未使用校验字节
*********************************************************/
u8 LCD_Data_Analysis(void)
{
//	u16 crc = 0;
	u8 res = ANA_SUCCESS;
	u16 data_index = 0;
//	u16 crc_start_index = 0;
//	u16 i = 0;
	
	Data_Frame_Receive.head 	= USART3_RX_BUF[data_index++];			// 帧头
	if(Data_Frame_Receive.head != FRAME_HEAD)							// 帧头发生错误，直接丢弃数据
	{
		res = ANA_HEAD_ERROR;
		return res;
	}
	Data_Frame_Receive.address   = USART3_RX_BUF[data_index++];			// 帧地址
	Data_Frame_Receive.function  = USART3_RX_BUF[data_index++];			// 功能字节
	Data_Frame_Receive.data_len  = USART3_RX_BUF[data_index++];			// 数据长度
	Data_Frame_Receive.data_len |= USART3_RX_BUF[data_index++]<<8;
	
//	crc_start_index = data_index;
	
	// 根据功能字节解析数据
	
	// 1.正常清洁模式（保存和不保存）
	if(Data_Frame_Receive.function == FUNCTION_CLEAN_MODE_NO_SAVE || Data_Frame_Receive.function == FUNCTION_CLEAN_MODE_SAVE)		
	{
		// 1
//			clean_mode_parameter.field_lens_choice = USART2_RX_BUF[data_index++]<<8;
//			clean_mode_parameter.field_lens_choice |= USART2_RX_BUF[data_index++];
//		data_index+=2;
		// 2
		clean_mode_parameter.galva_speed = USART3_RX_BUF[data_index++];
		clean_mode_parameter.galva_speed |= USART3_RX_BUF[data_index++]<<8;
		// 3
		clean_mode_parameter.laser_frq = USART3_RX_BUF[data_index++];
		clean_mode_parameter.laser_frq |= USART3_RX_BUF[data_index++]<<8;
//		data_index+=2;
		// 4
		clean_mode_parameter.laser_power = USART3_RX_BUF[data_index++];
		clean_mode_parameter.laser_power |= USART3_RX_BUF[data_index++]<<8;
		// 5
		clean_mode_parameter.laser_pulse_width = USART3_RX_BUF[data_index++];
		clean_mode_parameter.laser_pulse_width |= USART3_RX_BUF[data_index++]<<8;
//		data_index+=2;
		// 6
//			clean_mode_parameter.fill_spacing = USART2_RX_BUF[data_index++]<<8;
//			clean_mode_parameter.fill_spacing |= USART2_RX_BUF[data_index++];
//		data_index+=2;
		
		// 7
		clean_mode_parameter.fill_shape_choice = USART3_RX_BUF[data_index++];
		clean_mode_parameter.fill_shape_choice |= USART3_RX_BUF[data_index++]<<8;
		
		// 8
		clean_mode_parameter.shape_width = USART3_RX_BUF[data_index++];
		clean_mode_parameter.shape_width |= USART3_RX_BUF[data_index++]<<8;
		// 9
		clean_mode_parameter.shape_height = USART3_RX_BUF[data_index++];
		clean_mode_parameter.shape_height |= USART3_RX_BUF[data_index++]<<8;
		// 10
//			clean_mode_parameter.circle_outer_dia = USART2_RX_BUF[data_index++]<<8;
//			clean_mode_parameter.circle_outer_dia |= USART2_RX_BUF[data_index++];
//		data_index+=2;
		// 11
//			clean_mode_parameter.circle_inner_dia = USART2_RX_BUF[data_index++]<<8;
//			clean_mode_parameter.circle_inner_dia |= USART2_RX_BUF[data_index++];
//		data_index+=2;
		// 12
//			clean_mode_parameter.open_delay = USART2_RX_BUF[data_index++]<<8;
//			clean_mode_parameter.open_delay |= USART2_RX_BUF[data_index++];
//		data_index+=2;
		// 13
//			clean_mode_parameter.close_delay = USART2_RX_BUF[data_index++]<<8;
//			clean_mode_parameter.close_delay |= USART2_RX_BUF[data_index++];
//		data_index+=2;
	}
	else if(Data_Frame_Receive.function == FUNCTION_PARAM_MODE)
	{
		clean_param_mode = USART3_RX_BUF[data_index++];
	}
	else if(Data_Frame_Receive.function == FUNCTION_PARAM_MODE_REQ)
	{
		// 请求参数模式回传不需要任何数据
	}
	
	return res;
}

/*********************************************************
函数功能：串口屏进入初始化界面
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void LCD_Enter_Init(void)
{
	char send_buf[30];
	sprintf(send_buf,"page 0\xff\xff\xff");
	u3_printf(send_buf);
}


/*********************************************************
函数功能：串口屏进入主页面
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void LCD_Enter_Main(void)
{
	char send_buf[30];
	sprintf(send_buf,"page 1\xff\xff\xff");
	u3_printf(send_buf);
}

/*********************************************************
函数功能：串口屏初始化界面显示SD卡异常
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void LCD_Sdcard_Error(void)
{
	char send_buf[30];
	sprintf(send_buf,"page0.q0.picc=5\xff\xff\xff");
	u3_printf(send_buf);
}

/*********************************************************
函数功能：串口屏初始化界面显示SD卡异常
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void LCD_Sdcard_OK(void)
{
	char send_buf[30];
	sprintf(send_buf,"page0.q0.picc=6\xff\xff\xff");
	u3_printf(send_buf);
}

/*********************************************************
函数功能：串口屏参数模式界面选择按钮使能
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void LCD_Parammode_Button_Enable(void)
{
	char send_buf[30];
	sprintf(send_buf,"page1.b1.picc=0\xff\xff\xff");
	u3_printf(send_buf);
	sprintf(send_buf,"page1.b1.picc2=1\xff\xff\xff");
	u3_printf(send_buf);
}

/*********************************************************
函数功能：串口屏参数模式界面选择按钮失能
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void LCD_Parammode_Button_Disable(void)
{
	char send_buf[30];
	sprintf(send_buf,"page1.b1.picc=6\xff\xff\xff");
	u3_printf(send_buf);
	sprintf(send_buf,"page1.b1.picc2=6\xff\xff\xff");
	u3_printf(send_buf);
}

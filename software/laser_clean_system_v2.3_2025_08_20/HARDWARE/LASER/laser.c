#include "laser.h"
#include "delay.h"
#include "math.h"
#include "protocol.h"
// 清洁模式下相关参数结构体
Clean_Mode_ParameterTypeDef clean_mode_parameter;
// 清洁参数选择
uint8_t clean_param_mode = MODE_0;	// 当前的参数模式
uint8_t clean_param_mode_old = 0;	// 之前的参数模式
/*********************************************************
函数功能：激光发射器控制引脚初始化
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void Laser_Control_Init(u32 fm_psc, u32 fm_arr)
{    	 
	GPIO_InitTypeDef GPIO_InitStructure;
	
	NVIC_InitTypeDef NVIC_InitStructure;
	EXTI_InitTypeDef EXTI_InitStructure;
	
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	TIM_OCInitTypeDef  TIM_OCInitStructure;	
	
	RCC_AHB1PeriphClockCmd(LASER_IP_CLK, ENABLE);			// 使能功率控制引脚时钟
	RCC_AHB1PeriphClockCmd(LASER_CTRL_CLK, ENABLE);			// 使能其余控制引脚时钟
	RCC_AHB1PeriphClockCmd(LASER_WARN1_CLK, ENABLE);		// 使能输入报警引脚时钟
	RCC_AHB1PeriphClockCmd(LASER_WARN2_CLK, ENABLE);		// 使能输入报警引脚时钟
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);	// 使能SYSCFG时钟，外部中断配置需要
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM12,ENABLE);  	// TIM12时钟使能 
	GPIO_PinAFConfig(LASER_CTRL_PORT,GPIO_PinSource14,GPIO_AF_TIM12);  // GPIOB14复用为定时器12
	
	// GPIOC0-7初始化设置（IP0-7）
	GPIO_InitStructure.GPIO_Pin 	= LASER_GPIO_IP0 | LASER_GPIO_IP1 | LASER_GPIO_IP2 | LASER_GPIO_IP3 |
									  LASER_GPIO_IP4 | LASER_GPIO_IP5 | LASER_GPIO_IP6 | LASER_GPIO_IP7;
	GPIO_InitStructure.GPIO_Mode 	= GPIO_Mode_OUT;		// 普通输出模式
	GPIO_InitStructure.GPIO_OType 	= GPIO_OType_PP;		// 推挽输出
	GPIO_InitStructure.GPIO_Speed 	= GPIO_Speed_100MHz;	// 100MHz
	GPIO_InitStructure.GPIO_PuPd 	= GPIO_PuPd_UP;			// 上拉
	GPIO_Init(LASER_IP_PORT, &GPIO_InitStructure);			// 初始化
	
	GPIO_ResetBits(LASER_IP_PORT, LASER_GPIO_IP0 | LASER_GPIO_IP1 | LASER_GPIO_IP2 | LASER_GPIO_IP3 |
								  LASER_GPIO_IP4 | LASER_GPIO_IP5 | LASER_GPIO_IP6 | LASER_GPIO_IP7);				// 功率控制引脚复位拉低
	
	// GPIOB10-13，15）初始化设置（MOEN、PAEN、REDEN、PLATCH、ESTOP）
	GPIO_InitStructure.GPIO_Pin 	= LASER_GPIO_MOEN | LASER_GPIO_PAEN | LASER_GPIO_REDEN | LASER_GPIO_PLATCH | LASER_GPIO_ESTOP;
	GPIO_InitStructure.GPIO_Mode 	= GPIO_Mode_OUT;		// 普通输出模式
	GPIO_InitStructure.GPIO_OType 	= GPIO_OType_PP;		// 推挽输出
	GPIO_InitStructure.GPIO_Speed 	= GPIO_Speed_100MHz;	// 100MHz
	GPIO_InitStructure.GPIO_PuPd 	= GPIO_PuPd_UP;			// 上拉
	GPIO_Init(LASER_CTRL_PORT, &GPIO_InitStructure);		// 初始化
	
	GPIO_ResetBits(LASER_CTRL_PORT, LASER_GPIO_MOEN | LASER_GPIO_PAEN | LASER_GPIO_PLATCH);		// 控制引脚复位拉低	
	GPIO_SetBits(LASER_CTRL_PORT, LASER_GPIO_ESTOP | LASER_GPIO_REDEN);		// 红光引脚拉高，默认开启红光，急停信号高电平（正常）
	
	// GPIOA8，C9初始化设置（WRAN1、WARN2）
	GPIO_InitStructure.GPIO_Pin 	= LASER_GPIO_WARN1;
	GPIO_InitStructure.GPIO_Mode 	= GPIO_Mode_IN;						// 普通输入
	GPIO_InitStructure.GPIO_Speed 	= GPIO_Speed_100MHz;				// 100MHz
	GPIO_InitStructure.GPIO_PuPd 	= GPIO_PuPd_UP;						// 上拉
	GPIO_Init(LASER_WARN1_PORT, &GPIO_InitStructure);					// 初始化
	
	GPIO_InitStructure.GPIO_Pin 	= LASER_GPIO_WARN2;
	GPIO_Init(LASER_WARN2_PORT, &GPIO_InitStructure);					// 初始化
	
//	SYSCFG_EXTILineConfig(LASER_WARN1_PORTSOURCE, LASER_WARN1_PINSOURCE);		// PA8 连接到中断线8
	SYSCFG_EXTILineConfig(LASER_WARN2_PORTSOURCE, LASER_WARN2_PINSOURCE);		// PC9 连接到中断线9
	
	EXTI_InitStructure.EXTI_Line = LASER_WARN2_EXTI_LINE;
	EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;					// 中断事件
	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling; 			// 下降沿触发
	EXTI_InitStructure.EXTI_LineCmd = ENABLE;							// 中断线使能
	EXTI_Init(&EXTI_InitStructure);										// 配置
	
	NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;					// 外部中断5-9
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x00;		// 抢占优先级0
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x00;				// 子优先级0
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;						// 使能外部中断通道
	NVIC_Init(&NVIC_InitStructure);										// 配置
	
	// GPIOB14 初始化设置（FM）
	GPIO_InitStructure.GPIO_Pin 	= LASER_GPIO_FM;
	GPIO_InitStructure.GPIO_Mode 	= GPIO_Mode_AF;						// 复用功能
	GPIO_InitStructure.GPIO_OType 	= GPIO_OType_PP;					// 推挽输出
	GPIO_InitStructure.GPIO_Speed 	= GPIO_Speed_100MHz;				// 100MHz
	GPIO_InitStructure.GPIO_PuPd 	= GPIO_PuPd_UP;						// 上拉
	GPIO_Init(LASER_CTRL_PORT, &GPIO_InitStructure);					// 初始化
		
	TIM_TimeBaseStructure.TIM_Prescaler=fm_psc;  						// 定时器分频
	TIM_TimeBaseStructure.TIM_CounterMode=TIM_CounterMode_Up; 			// 向上计数模式
	TIM_TimeBaseStructure.TIM_Period=fm_arr;   							// 自动重装载值
	TIM_TimeBaseStructure.TIM_ClockDivision=TIM_CKD_DIV1; 				// 定时器时钟分频
	TIM_TimeBaseInit(LASER_FM_TIMER,&TIM_TimeBaseStructure);			// 初始化定时器12
		
	TIM_SetCompare1(LASER_FM_TIMER, fm_psc/2);							// 修改比较值，修改占空比
		
	//初始化TIM12 Channel1 PWM模式	 	
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; 					// 选择定时器模式:TIM脉冲宽度调制模式2
 	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable; 		// 比较输出使能
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_Low; 			// 输出极性:TIM输出比较极性低
	TIM_OC1Init(LASER_FM_TIMER, &TIM_OCInitStructure);  				// 根据T指定的参数初始化外设TIM12 OC1

	TIM_OC1PreloadConfig(LASER_FM_TIMER, TIM_OCPreload_Enable);  		// 使能TIM12在CCR1上的预装载寄存器
 
	TIM_ARRPreloadConfig(LASER_FM_TIMER,ENABLE);						// ARPE使能 
	
	TIM_Cmd(LASER_FM_TIMER, ENABLE);  									// 使能TIM12
}

// 温度报警外部中断
void EXTI9_5_IRQHandler(void)
{
	if(EXTI_GetFlagStatus(LASER_WARN2_EXTI_LINE) == SET) 	// WARN2下降沿被触发
	{
		if(LASER_WARN1 == RESET)	// 且WARN1为低电平，激光器温度报警被触发
		{
			
		}
		EXTI_ClearITPendingBit(LASER_WARN2_EXTI_LINE);			// 清除LINE9上的中断标志位 
	}
}

/*********************************************************
函数功能：参数初始化
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void Laser_Clean_Mode_Param_Init(void)
{
	clean_mode_parameter.field_lens_choice 	= FIELD_LENS_CHOICE_INIT;		// 场镜选择，单位：mm（焦距）
	clean_mode_parameter.galva_speed 		= GALVA_SPEED_INIT;				// 振镜速度，单位：m/s
	clean_mode_parameter.laser_frq 			= LASER_FRQ_INIT;				// 激光频率，单位：kHz
	clean_mode_parameter.laser_power 		= LASER_POWER_INIT;				// 激光功率，单位：%
	clean_mode_parameter.laser_pulse_width 	= LASER_PULSE_WIDTH_INIT;		// 激光脉宽，单位：ns
	clean_mode_parameter.fill_spacing 		= FILL_SPACING_INIT;			// 填充间距
	
	clean_mode_parameter.fill_shape_choice 	= FILL_SHAPE_CHOICE_INIT;		// 形状选择
	
	clean_mode_parameter.shape_width 		= SHAPE_WIDTH_INIT;				// 图形长度，单位：mm
	clean_mode_parameter.shape_height 		= SHAPE_HEIGHT_INIT;			// 图形宽度，单位：mm
	clean_mode_parameter.circle_outer_dia 	= CIRCLE_OUTER_DIA_INIT;		// 圆形外径，单位：mm
	clean_mode_parameter.circle_inner_dia 	= CIRCLE_INNER_DIA_INIT;		// 圆形外径，单位：mm
	clean_mode_parameter.open_delay 		= OPEN_DELAY_INIT;				// 开光延时，单位：us
	clean_mode_parameter.close_delay 		= CLOSE_DELAY_INIT;				// 关光延时，单位：us
}

/*********************************************************
函数功能：脉宽设置
入口参数：pulse_width：脉宽
函数返回：无
备    注：无
*********************************************************/
static void Laser_Pulse_Width_Config(u16 pulse_width)
{
	u8 reden_level = LASER_REDEN_IN;		// 获取当前Pin22（红光引脚）电平
	u8 ip1_level = LASER_IP1_IN;			// 获取当前Pin2电平
	u8 ip2_level = LASER_IP2_IN;			// 获取当前Pin3电平
	
	u8 pulse_width_active_cmd = 0xA5;		// 激活脉宽控制指令
	u8 pulse_width_config_cmd = 0x01;		// 设定脉宽指令
	
	s8 i = 0;
	
	// 起始阶段
	LASER_IP1 = 0;
	LASER_IP2 = 0;
	LASER_REDEN = 1;	// 确保P22为高电平
	delay_us(15);		// 延时，至少10us
	
	// 1. 输出 激活脉宽控制指令
	for(i=7; i>=0 ; i--)
	{
		LASER_IP1 = (pulse_width_active_cmd>>i) & 0x01;
		
		// 时钟信号
		delay_us(50);
    LASER_IP2 = 1;  	// 上升沿
		delay_us(50);
    LASER_IP2 = 0; 		// 下降沿
	}
	
	// 2. 输出 设定脉宽指令
	for(i=7; i>=0 ; i--)
	{
		LASER_IP1 = (pulse_width_config_cmd>>i) & 0x01;
		
		// 时钟信号
		delay_us(50);
    LASER_IP2 = 1;  	// 上升沿
		delay_us(50);
    LASER_IP2 = 0; 		// 下降沿
	}
	
	// 3. 输出 具体的脉宽
	for(i=15; i>=0 ; i--)
	{
		LASER_IP1 = (pulse_width>>i) & 0x01;
		
		// 时钟信号
		delay_us(50);
    LASER_IP2 = 1;  	// 上升沿
		delay_us(50);
		LASER_IP2 = 0; 		// 下降沿
	}
	
	// 结束阶段
	delay_us(15);		// 延时，至少10us
	LASER_REDEN = reden_level;	// 恢复Pin22（红光引脚）电平
	LASER_IP1 = ip1_level;				// 恢复Pin2电平
	LASER_IP2 = ip2_level;				// 恢复Pin3电平
}

/*********************************************************
函数功能：功率设置
入口参数：power_percentage：功率百分比
函数返回：无
备    注：无
*********************************************************/
static void Laser_Power_Config(u16 power_percentage)
{
	u8 power_data = (u8)(round(1.0 * 255 * power_percentage / 100));		// 功率百分比转8位
	
	LASER_REDEN = 0;	// 关闭红光
	LASER_PLATCH = 0;
	delay_ms(1);
	
	// 设置功率引脚
//	LASER_IP0 = power_data & 0x01;
//	LASER_IP1 = (power_data>>1) & 0x01;
//	LASER_IP2 = (power_data>>2) & 0x01;
//	LASER_IP3 = (power_data>>3) & 0x01;
//	LASER_IP4 = (power_data>>4) & 0x01;
//	LASER_IP5 = (power_data>>5) & 0x01;
//	LASER_IP6 = (power_data>>6) & 0x01;
//	LASER_IP7 = (power_data>>7) & 0x01;
	GPIOC->ODR &= 0xFFFFFF00;	// 清空低8位
	GPIOC->ODR |= power_data;	// 设置低8位
	
	// 设置功率锁存引脚（上升沿）
	delay_ms(1);
	LASER_PLATCH = 1;	// 锁存信号拉高
	delay_ms(1);
	LASER_PLATCH = 0;	// 锁存信号重新拉低
	LASER_REDEN = 1;	// 重新打开红光
}

/*********************************************************
函数功能：设置激光器频率
入口参数：laser_frq：激光器的频率，单位：kHz
函数返回：无
备    注：无
*********************************************************/
static void Laser_Frq_Config(u16 laser_frq)
{
	u32 arr = LASER_FM_TIMER_COUNT_FRQ / laser_frq;	// 计算自动重装载值
	u32 compare = arr / 2;							// 计算比较器值，尽量保证占空比为50%（方波）
	
	TIM_SetAutoreload(LASER_FM_TIMER, arr - 1);			// 设置自动重装载值
	TIM_SetCompare1(LASER_FM_TIMER, compare);		// 修改比较值
}

/*********************************************************
函数功能：打开激光器
入口参数：laser_frq：激光器的频率，单位：kHz
函数返回：无
备    注：无
*********************************************************/
void Laser_Open(void)
{
	LASER_REDEN = 0;				// 先关闭红光
	delay_ms(1);
	
	LASER_MOEN = 1;
	delay_ms(8);
	LASER_PAEN = 1;
}

/*********************************************************
函数功能：关闭激光器
入口参数：无
函数返回：无
备    注：无
*********************************************************/
void Laser_Close(void)
{
	LASER_PAEN = 0;
	delay_ms(1);
	LASER_MOEN = 0;
	delay_ms(1);
	LASER_REDEN = 1;	// 重新打开红光
}

/*********************************************************
函数功能：参数设置
入口参数：无
函数返回：激光限幅并转换后的速度
备    注：无
*********************************************************/
u16 Laser_Param_Set(void)
{
	Laser_Power_Config(clean_mode_parameter.laser_power);				// 配置功率
	Laser_Frq_Config(clean_mode_parameter.laser_frq);					// 配置调制频率
	Laser_Pulse_Width_Config(clean_mode_parameter.laser_pulse_width);	// 配置脉宽
	
	// 相关参数转移：数据接收结构体 -> 填充/轨迹控制结构体
	Fill_And_TrackStructure.rec_track_width  = clean_mode_parameter.shape_width * 100;	// (mm -> 丝)
	Fill_And_TrackStructure.rec_track_height = clean_mode_parameter.shape_height * 100;
//	Fill_And_TrackStructure.fill_gap		 = clean_mode_parameter.fill_spacing;	
	Fill_And_TrackStructure.fill_shape		 = clean_mode_parameter.fill_shape_choice;

	// 扫描速度限幅
	if(clean_mode_parameter.galva_speed >= 20)
		clean_mode_parameter.galva_speed = 20;
	if(clean_mode_parameter.galva_speed <= 1)
		clean_mode_parameter.galva_speed = 1;
	return (101 - 5 * clean_mode_parameter.galva_speed);
}

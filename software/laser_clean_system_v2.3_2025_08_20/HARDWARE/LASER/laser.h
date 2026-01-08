#ifndef __LASER_H__
#define __LASER_H__	
#include "sys.h"
#include "galvanometer.h"

//========================相关引脚定义===========================//
#define LASER_IP_CLK				RCC_AHB1Periph_GPIOC
#define LASER_IP_PORT 				GPIOC
#define LASER_GPIO_IP0				GPIO_Pin_0
#define LASER_GPIO_IP1				GPIO_Pin_1
#define LASER_GPIO_IP2				GPIO_Pin_2
#define LASER_GPIO_IP3				GPIO_Pin_3
#define LASER_GPIO_IP4				GPIO_Pin_4
#define LASER_GPIO_IP5				GPIO_Pin_5
#define LASER_GPIO_IP6				GPIO_Pin_6
#define LASER_GPIO_IP7				GPIO_Pin_7

#define LASER_CTRL_CLK				RCC_AHB1Periph_GPIOB
#define LASER_CTRL_PORT 			GPIOB
#define LASER_GPIO_MOEN				GPIO_Pin_10
#define LASER_GPIO_PAEN				GPIO_Pin_11
#define LASER_GPIO_REDEN			GPIO_Pin_12
#define LASER_GPIO_PLATCH			GPIO_Pin_13
#define LASER_GPIO_FM				GPIO_Pin_14
#define LASER_GPIO_ESTOP			GPIO_Pin_15


#define LASER_WARN1_CLK				RCC_AHB1Periph_GPIOA
#define LASER_WARN1_PORT 			GPIOA
#define LASER_GPIO_WARN1			GPIO_Pin_8
#define LASER_WARN1_PORTSOURCE		EXTI_PortSourceGPIOA
#define LASER_WARN1_PINSOURCE		EXTI_PinSource8
#define LASER_WARN1_EXTI_LINE		EXTI_Line8

#define LASER_WARN2_CLK				RCC_AHB1Periph_GPIOC
#define LASER_WARN2_PORT 			GPIOC
#define LASER_GPIO_WARN2			GPIO_Pin_9
#define LASER_WARN2_PORTSOURCE		EXTI_PortSourceGPIOC
#define LASER_WARN2_PINSOURCE		EXTI_PinSource9
#define LASER_WARN2_EXTI_LINE		EXTI_Line9

#define LASER_IP0 					PCout(0)	
#define LASER_IP1 					PCout(1)
#define LASER_IP2					PCout(2)
#define LASER_IP3					PCout(3)
#define LASER_IP4 					PCout(4)
#define LASER_IP5 					PCout(5)
#define LASER_IP6 					PCout(6)
#define LASER_IP7 					PCout(7)	
#define LASER_IP1_IN 				PCin(1)
#define LASER_IP2_IN				PCin(2)	

#define LASER_MOEN 					PBout(10)			// MOEN
#define LASER_PAEN 					PBout(11)			// PAEN
#define LASER_REDEN 				PBout(12)			// REDEN
#define LASER_REDEN_IN				PBin(12)			// 读取REDEN的电平
#define LASER_PLATCH 				PBout(13)			// PLATCH
#define LASER_ESTOP 				PBout(15)			// PLATCH

#define LASER_WARN1 				PCin(8)				// WARN1
#define LASER_WARN2 				PCin(9)				// WARN2

#define LASER_FM_TIMER				TIM12
#define LASER_FM_TIMER_COUNT_FRQ	12000				// FM定时器计数频率，单位kHz
#define LASER_FM_TIMER_PSR			7-1					// 定时器预分频系数

//========================参数初始值===========================//
#define FIELD_LENS_CHOICE_INIT		254		// mm
#define GALVA_SPEED_INIT			20		// m/s
#define LASER_FRQ_INIT				500		// kHz，最大6000kHz
#define LASER_POWER_INIT			80		// %
#define	LASER_PULSE_WIDTH_INIT		200		// ns
#define	FILL_SPACING_INIT			20

#define FILL_SHAPE_CHOICE_INIT		FILL_LINE_INDEX	// 初始形状

#define SHAPE_WIDTH_INIT			250		// mm
#define SHAPE_HEIGHT_INIT			50		// mm
#define CIRCLE_OUTER_DIA_INIT		0		// mm
#define CIRCLE_INNER_DIA_INIT		0		// mm
#define OPEN_DELAY_INIT				10		// us
#define CLOSE_DELAY_INIT			5		// us

// 正常清洁模式下，相关参数
typedef struct Clean_Mode_Parameter
{
	u16 field_lens_choice;			// 场镜选择，单位：mm（焦距）
	
	u16 galva_speed;				// 振镜速度，单位：m/s
	u16 laser_frq;					// 激光频率，单位：kHz
	u16 laser_power;				// 激光功率，单位：%
	u16 laser_pulse_width;			// 激光脉宽，单位：ns
	
	u16 fill_spacing;				// 填充间距，单位：mm
	
	u16 fill_shape_choice;			// 填充形状选择
	
	u16 shape_width;				// 图形长度，单位：mm
	u16 shape_height;				// 图形宽度，单位：mm
	u16 circle_outer_dia;			// 圆形外径，单位：mm
	u16 circle_inner_dia;			// 圆形外径，单位：mm
	
	u16 open_delay;					// 开光延时，单位：us
	u16 close_delay;				// 关光延时，单位：us
}Clean_Mode_ParameterTypeDef;

extern Clean_Mode_ParameterTypeDef clean_mode_parameter;
extern uint8_t clean_param_mode;
extern uint8_t clean_param_mode_old;

extern void Laser_Control_Init(u32 fm_psc, u32 fm_arr);
extern void Laser_Clean_Mode_Param_Init(void);

extern void Laser_Open(void);
extern void Laser_Close(void);

extern u16 Laser_Param_Set(void);
#endif

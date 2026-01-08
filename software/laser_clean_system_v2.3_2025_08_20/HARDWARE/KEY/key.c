#include "key.h"
#include "delay.h" 

//按键初始化函数
void KEY_Init(void)
{
	GPIO_InitTypeDef  GPIO_InitStructure;

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);	//使能GPIOA时钟

	GPIO_InitStructure.GPIO_Pin 	= GPIO_Pin_4; 			// KEY_USR对应引脚
	GPIO_InitStructure.GPIO_Mode 	= GPIO_Mode_IN;			// 普通输入模式
	GPIO_InitStructure.GPIO_Speed 	= GPIO_Speed_100MHz;	// 100M
	GPIO_InitStructure.GPIO_PuPd 	= GPIO_PuPd_UP;			// 上拉
	GPIO_Init(GPIOA, &GPIO_InitStructure);					// 初始化GPIOA4
} 


// 全局变量
ButtonState btnState = STATE_IDLE;
uint8_t doubleClickFlag = 0;
//uint8_t sigleClickFlag = 0;
uint32_t pressTimer = 0;

// 按键扫描函数 (在定时器中断中调用)
void Button_Scan(void) 
{
    static uint8_t debounceCnt = 0;
    uint8_t currentState = KEY_USR;
    
    // 状态机处理
    switch (btnState) 
	{
        case STATE_IDLE:
            if (currentState == 0) 	// 按键按下(低电平)
			{ 	
                debounceCnt++;
                if (debounceCnt >= 2) // 20ms消抖
				{ 
                    btnState = STATE_FIRST_PRESS;
                    debounceCnt = 0;
                }
            } 
			else 
			{
                debounceCnt = 0;
            }
            break;
            
        case STATE_FIRST_PRESS:
            if (currentState == 1) 	// 按键释放
			{ 
                debounceCnt++;
                if (debounceCnt >= 2) 
				{
                    btnState = STATE_FIRST_RELEASE;
                    pressTimer = 0; // 开始双击计时
                    debounceCnt = 0;
//					sigleClickFlag = 1;		// 已检测到单击
                }
            } 
			else 
			{
                debounceCnt = 0;
            }
            break;
            
        case STATE_FIRST_RELEASE:
            pressTimer++;
            if (pressTimer > DOUBLE_CLICK_TIME) 
			{
                btnState = STATE_IDLE; // 超时回到空闲状态
            }
            
            if (currentState == 0) // 再次按下
			{ 
                debounceCnt++;
                if (debounceCnt >= 2) 
				{
                    btnState = STATE_SECOND_PRESS;
                    debounceCnt = 0;
                }
            } 
			else 
			{
                debounceCnt = 0;
            }
            break;
            
        case STATE_SECOND_PRESS:
            doubleClickFlag = 1; 	// 检测到双击，并且第二次按下还未释放
			if(currentState == 1) 	// 按键释放
			{ 
				doubleClickFlag = 0;		// 复位双击按键标志，表示双击已释放
				btnState = STATE_IDLE;
			}
            break;
    }
}

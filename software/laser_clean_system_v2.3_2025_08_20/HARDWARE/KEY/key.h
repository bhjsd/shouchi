#ifndef __KEY_H
#define __KEY_H	 
#include "sys.h" 

/*下面的方式是通过直接操作库函数方式读取IO*/
#define KEY_USR		PAin(4) // PA4

// 双击时间阈值 (300ms)
#define DOUBLE_CLICK_TIME 30 // 30 * 10ms = 300ms

// 按键状态机
typedef enum {
    STATE_IDLE,          // 空闲状态
    STATE_FIRST_PRESS,   // 第一次按下
    STATE_FIRST_RELEASE, // 第一次释放
    STATE_SECOND_PRESS   // 第二次按下
}ButtonState;

extern uint8_t doubleClickFlag;
extern uint8_t sigleClickFlag;

extern void KEY_Init(void);	//IO初始化
extern void Button_Scan(void);	// 双击按钮检测
#endif

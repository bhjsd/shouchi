#ifndef _TIMER_H
#define _TIMER_H
#include "sys.h"

extern void TIM2_Int_Init(u16 arr,u16 psc);
extern void TIM3_Int_Init(u16 arr,u16 psc);
extern void TIM7_Int_Init(u16 arr,u16 psc);
extern void TIM6_Int_Init(u16 arr,u16 psc);
#endif

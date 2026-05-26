#ifndef __TIMER_H
#define __TIMER_H

#include "ch32v30x.h"

void Tim3_Init(u16 arr,u16 psc);
void TIM3_IRQHandler(void);//√ø1∫¡√Î
uint32_t millis(void);

#endif


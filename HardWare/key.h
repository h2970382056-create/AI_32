#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"
#include "app_sm.h"

void Key_Init(void);
void Key_Scan1ms(void);
key_event_t Key_GetEvent(void);

#endif

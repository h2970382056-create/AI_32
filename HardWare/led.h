#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"
#include "app_sm.h"

/* LED ¡¡∂»µ»º∂ */
typedef enum
{
    LED_LEVEL_OFF = 0,
    LED_LEVEL_DIM = 25,
    LED_LEVEL_FULL = 100
} led_level_t;

void Led_Init(void);
void Led_Task1ms(void);

void Led_SetLevel(led_level_t l1, led_level_t l2, led_level_t l3);
void Led_AllOff(void);

void Led_ShowStop(void);
void Led_ShowReset(void);
void Led_ShowStandby(void);
void Led_ShowPause(void);
void Led_ShowOverCurrent(void);
void Led_ShowCharge(void);
void Led_ShowLowBattery(void);

void Led_ShowSpeedPattern(speed_level_t speed);
void Led_StartSpeedSwitchAnim(speed_level_t speed);
void Led_ShowBoostRunning(void);

#endif

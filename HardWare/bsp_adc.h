#ifndef __BSP_ADC_H
#define __BSP_ADC_H

#include "stm32f10x.h"

void Bsp_AdcInit(void);
uint16_t Bsp_AdcReadMotorCurrent(void);
uint16_t Bsp_AdcReadBattery(void);
uint16_t Bsp_AdcReadBatteryMv(void);

#endif

#ifndef __BSP_INPUT_H
#define __BSP_INPUT_H

#include "stm32f10x.h"

void Bsp_InputInit(void);
uint8_t Bsp_IsHallTriggered(void);
uint8_t Bsp_IsChargeOnline(void);
uint8_t Bsp_IsOverCurrent(void);
uint16_t Bsp_GetMotorCurrentAdc(void);
uint16_t Bsp_GetBatteryAdc(void);
uint16_t Bsp_GetBatteryMv(void);

#endif

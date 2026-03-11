#ifndef __MOTOR_H
#define __MOTOR_H

#include "stm32f10x.h"

/* µç»ú¿ØÖÆÃüÁî */
typedef enum
{
    MOTOR_CMD_STOP = 0,
    MOTOR_CMD_FWD,
    MOTOR_CMD_REV,
    MOTOR_CMD_BRAKE
} motor_cmd_t;

void Motor_Init(void);
void Motor_SetDuty(uint8_t duty);
void Motor_SetCommand(motor_cmd_t cmd);

void Motor_RunForward(void);
void Motor_RunReverse(void);
void Motor_Stop(void);
void Motor_Brake(void);
void Motor_StartReset(void);

#endif

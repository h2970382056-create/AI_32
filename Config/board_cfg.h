#ifndef __BOARD_CFG_H
#define __BOARD_CFG_H

#include "stm32f10x.h"

/* 电机引脚与定时器映射 */
#define MOTOR_GPIO                   GPIOA
#define MOTOR_GPIO_CLK               RCC_APB2Periph_GPIOA
#define MOTOR_AFIO_CLK               RCC_APB2Periph_AFIO
#define MOTOR_IN1_PIN                GPIO_Pin_6
#define MOTOR_IN2_PIN                GPIO_Pin_7

#define MOTOR_TIM                    TIM3
#define MOTOR_TIM_CLK                RCC_APB1Periph_TIM3
#define MOTOR_TIM_PSC                (0u)
#define MOTOR_TIM_ARR                (3599u)   /* 72MHz / 3600 = 20kHz */

/* 按键输入 */
#define KEY_GPIO                     GPIOC
#define KEY_GPIO_CLK                 RCC_APB2Periph_GPIOC
#define KEY_S1_PIN                   GPIO_Pin_8
#define KEY_S2_PIN                   GPIO_Pin_9
#define KEY_S3_PIN                   GPIO_Pin_10

/* LED 输出 */
#define LED_GPIO                     GPIOB
#define LED_GPIO_CLK                 RCC_APB2Periph_GPIOB
#define LED1_PIN                     GPIO_Pin_7
#define LED2_PIN                     GPIO_Pin_8
#define LED3_PIN                     GPIO_Pin_9

/* 霍尔输入 */
#define HALL_GPIO                    GPIOA
#define HALL_GPIO_CLK                RCC_APB2Periph_GPIOA
#define HALL_PIN                     GPIO_Pin_9
#define HALL_ACTIVE_LEVEL            Bit_RESET

/* 充电与过流检测 */
#define CHARGE_DET_ENABLE            1
#if CHARGE_DET_ENABLE
#define CHARGE_GPIO                  GPIOA
#define CHARGE_GPIO_CLK              RCC_APB2Periph_GPIOA
#define CHARGE_PIN                   GPIO_Pin_10
#define CHARGE_ACTIVE_LEVEL          Bit_RESET
#endif

#define OCP_DET_ENABLE               0
#if OCP_DET_ENABLE
#define OCP_GPIO                     GPIOB
#define OCP_GPIO_CLK                 RCC_APB2Periph_GPIOB
#define OCP_PIN                      GPIO_Pin_12
#define OCP_ACTIVE_LEVEL             Bit_SET
#endif

/* 按键时序参数 */
#define KEY_FILTER_MS                20u
#define KEY_LONG_MS                  1500u
#define KEY_DOUBLE_MS                300u
#define KEY_EVT_Q_SIZE               8u

/* 电机占空比参数 */
#define DUTY_LOW_PERCENT             70u
#define DUTY_MID_PERCENT             85u
#define DUTY_HIGH_PERCENT            100u
#define DUTY_RESET_PERCENT           70u

/* 运行模式时序 */
#define CYCLE_MODE_PERIOD_MS         4000u
#define CYCLE_MODE_HALF_MS           2000u

/* 过流保护时序 */
#define OCP_HICCUP_STOP_MS           3000u
#define OCP_HICCUP_RUN_MS            3000u

/* 状态超时参数 */
#define RESET_TIMEOUT_MS             10000u
#define STANDBY_TIMEOUT_MS           300000u

#endif
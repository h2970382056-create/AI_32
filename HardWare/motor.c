#include "motor.h"
#include "board_cfg.h"

/* 当前保存的电机占空比 */
static uint8_t s_motor_duty = DUTY_LOW_PERCENT;

/* 占空比转换为 CCR 值 */
static uint16_t Motor_DutyToCcr(uint8_t duty)
{
    uint32_t ccr;

    if (duty >= 100u)
    {
        return MOTOR_TIM_ARR;
    }

    ccr = (uint32_t)(MOTOR_TIM_ARR + 1u) * (uint32_t)duty;
    ccr /= 100u;

    if (ccr > MOTOR_TIM_ARR)
    {
        ccr = MOTOR_TIM_ARR;
    }

    return (uint16_t)ccr;
}

static void Motor_SetCCR1(uint16_t ccr)
{
    TIM_SetCompare1(MOTOR_TIM, ccr);
}

static void Motor_SetCCR2(uint16_t ccr)
{
    TIM_SetCompare2(MOTOR_TIM, ccr);
}

void Motor_Init(void)
{
    GPIO_InitTypeDef gpio_init_structure;
    TIM_TimeBaseInitTypeDef tim_base_init_structure;
    TIM_OCInitTypeDef tim_oc_init_structure;

    RCC_APB2PeriphClockCmd(MOTOR_GPIO_CLK | MOTOR_AFIO_CLK, ENABLE);
    RCC_APB1PeriphClockCmd(MOTOR_TIM_CLK, ENABLE);

    gpio_init_structure.GPIO_Pin = MOTOR_IN1_PIN | MOTOR_IN2_PIN;
    gpio_init_structure.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio_init_structure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MOTOR_GPIO, &gpio_init_structure);

    tim_base_init_structure.TIM_Period = MOTOR_TIM_ARR;
    tim_base_init_structure.TIM_Prescaler = MOTOR_TIM_PSC;
    tim_base_init_structure.TIM_ClockDivision = TIM_CKD_DIV1;
    tim_base_init_structure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(MOTOR_TIM, &tim_base_init_structure);

    TIM_OCStructInit(&tim_oc_init_structure);
    tim_oc_init_structure.TIM_OCMode = TIM_OCMode_PWM1;
    tim_oc_init_structure.TIM_OutputState = TIM_OutputState_Enable;
    tim_oc_init_structure.TIM_Pulse = 0u;
    tim_oc_init_structure.TIM_OCPolarity = TIM_OCPolarity_High;

    TIM_OC1Init(MOTOR_TIM, &tim_oc_init_structure);
    TIM_OC1PreloadConfig(MOTOR_TIM, TIM_OCPreload_Enable);

    TIM_OC2Init(MOTOR_TIM, &tim_oc_init_structure);
    TIM_OC2PreloadConfig(MOTOR_TIM, TIM_OCPreload_Enable);

    TIM_ARRPreloadConfig(MOTOR_TIM, ENABLE);
    TIM_Cmd(MOTOR_TIM, ENABLE);

    /* 上电后默认停止，避免误动作 */
    Motor_Stop();
}

void Motor_SetDuty(uint8_t duty)
{
    if (duty > 100u)
    {
        duty = 100u;
    }

    s_motor_duty = duty;
}

void Motor_SetCommand(motor_cmd_t cmd)
{
    uint16_t ccr;

    ccr = Motor_DutyToCcr(s_motor_duty);

    switch (cmd)
    {
        case MOTOR_CMD_FWD:
            Motor_SetCCR1(ccr);
            Motor_SetCCR2(0u);
            break;

        case MOTOR_CMD_REV:
            Motor_SetCCR1(0u);
            Motor_SetCCR2(ccr);
            break;

        case MOTOR_CMD_BRAKE:
            Motor_SetCCR1(MOTOR_TIM_ARR);
            Motor_SetCCR2(MOTOR_TIM_ARR);
            break;

        case MOTOR_CMD_STOP:
        default:
            Motor_SetCCR1(0u);
            Motor_SetCCR2(0u);
            break;
    }
}

void Motor_RunForward(void)
{
    Motor_SetCommand(MOTOR_CMD_FWD);
}

void Motor_RunReverse(void)
{
    Motor_SetCommand(MOTOR_CMD_REV);
}

void Motor_Stop(void)
{
    Motor_SetCommand(MOTOR_CMD_STOP);
}

void Motor_Brake(void)
{
    Motor_SetCommand(MOTOR_CMD_BRAKE);
}

void Motor_StartReset(void)
{
    /* 复位阶段固定为正转 */
    Motor_SetDuty(DUTY_RESET_PERCENT);
    Motor_RunForward();
}

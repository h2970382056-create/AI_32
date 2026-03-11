#include "led.h"
#include "board_cfg.h"

#define LED_PWM_PERIOD_MS       4u
#define LED_SWITCH_BLINK_MS     500u
#define LED_BOOST_STEP_MS       500u
#define LED_LOW_BAT_BLINK_MS    250u

typedef enum
{
    LED_MODE_NORMAL = 0,
    LED_MODE_SPEED_SWITCH,
    LED_MODE_BOOST_RUNNING,
    LED_MODE_LOW_BATTERY,
    LED_MODE_CHARGE_RUNNING
} led_mode_t;

static uint8_t s_led1_level = 0u;
static uint8_t s_led2_level = 0u;
static uint8_t s_led3_level = 0u;
static uint8_t s_pwm_tick = 0u;

static led_mode_t s_led_mode = LED_MODE_NORMAL;

static uint16_t s_switch_timer_ms = 0u;
static speed_level_t s_target_speed = SPEED_LOW;

static uint16_t s_boost_timer_ms = 0u;
static uint8_t s_boost_index = 0u;

static uint16_t s_low_bat_timer_ms = 0u;
static uint8_t s_low_bat_on = 1u;

/* 低电平点亮 LED */
static void Led_WritePin(uint16_t pin, uint8_t on)
{
    if (on != 0u)
    {
        GPIO_ResetBits(LED_GPIO, pin);
    }
    else
    {
        GPIO_SetBits(LED_GPIO, pin);
    }
}

/* 将亮度等级转换为软件 PWM 输出 */
static uint8_t Led_LevelToOnOff(uint8_t level)
{
    if (level >= LED_LEVEL_FULL)
    {
        return 1u;
    }

    if (level == LED_LEVEL_OFF)
    {
        return 0u;
    }

    if (level == LED_LEVEL_DIM)
    {
        return (s_pwm_tick == 0u) ? 1u : 0u;
    }

    return 0u;
}

static void Led_RefreshOutput(void)
{
    Led_WritePin(LED1_PIN, Led_LevelToOnOff(s_led1_level));
    Led_WritePin(LED2_PIN, Led_LevelToOnOff(s_led2_level));
    Led_WritePin(LED3_PIN, Led_LevelToOnOff(s_led3_level));
}

/* 根据速度档位设置常态显示 */
static void Led_ApplySpeedPattern(speed_level_t speed)
{
    switch (speed)
    {
        case SPEED_LOW:
            s_led1_level = LED_LEVEL_FULL;
            s_led2_level = LED_LEVEL_DIM;
            s_led3_level = LED_LEVEL_DIM;
            break;

        case SPEED_MID:
            s_led1_level = LED_LEVEL_DIM;
            s_led2_level = LED_LEVEL_FULL;
            s_led3_level = LED_LEVEL_DIM;
            break;

        case SPEED_HIGH:
            s_led1_level = LED_LEVEL_DIM;
            s_led2_level = LED_LEVEL_DIM;
            s_led3_level = LED_LEVEL_FULL;
            break;

        default:
            s_led1_level = LED_LEVEL_FULL;
            s_led2_level = LED_LEVEL_DIM;
            s_led3_level = LED_LEVEL_DIM;
            break;
    }
}

void Led_Init(void)
{
    GPIO_InitTypeDef gpio_init_structure;

    RCC_APB2PeriphClockCmd(LED_GPIO_CLK, ENABLE);

    gpio_init_structure.GPIO_Pin = LED1_PIN | LED2_PIN | LED3_PIN;
    gpio_init_structure.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio_init_structure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_GPIO, &gpio_init_structure);

    s_led1_level = LED_LEVEL_OFF;
    s_led2_level = LED_LEVEL_OFF;
    s_led3_level = LED_LEVEL_OFF;
    s_led_mode = LED_MODE_NORMAL;

    Led_RefreshOutput();
}

void Led_SetLevel(led_level_t l1, led_level_t l2, led_level_t l3)
{
    s_led_mode = LED_MODE_NORMAL;
    s_led1_level = (uint8_t)l1;
    s_led2_level = (uint8_t)l2;
    s_led3_level = (uint8_t)l3;
}

void Led_AllOff(void)
{
    Led_SetLevel(LED_LEVEL_OFF, LED_LEVEL_OFF, LED_LEVEL_OFF);
}

void Led_ShowStop(void)
{
    Led_AllOff();
}

void Led_ShowReset(void)
{
    Led_SetLevel(LED_LEVEL_FULL, LED_LEVEL_FULL, LED_LEVEL_FULL);
}

void Led_ShowStandby(void)
{
    Led_SetLevel(LED_LEVEL_DIM, LED_LEVEL_DIM, LED_LEVEL_DIM);
}

void Led_ShowPause(void)
{
    Led_SetLevel(LED_LEVEL_OFF, LED_LEVEL_OFF, LED_LEVEL_OFF);
}

void Led_ShowOverCurrent(void)
{
    Led_SetLevel(LED_LEVEL_FULL, LED_LEVEL_FULL, LED_LEVEL_FULL);
}

void Led_ShowCharge(void)
{
    Led_SetLevel(LED_LEVEL_DIM, LED_LEVEL_DIM, LED_LEVEL_DIM);
}

void Led_ShowLowBattery(void)
{
    s_led_mode = LED_MODE_LOW_BATTERY;
    s_low_bat_timer_ms = 0u;
    s_low_bat_on = 1u;
    s_led1_level = LED_LEVEL_FULL;
    s_led2_level = LED_LEVEL_FULL;
    s_led3_level = LED_LEVEL_FULL;
}

void Led_ShowSpeedPattern(speed_level_t speed)
{
    s_led_mode = LED_MODE_NORMAL;
    Led_ApplySpeedPattern(speed);
}

/* 开始档位切换动画 */
void Led_StartSpeedSwitchAnim(speed_level_t speed)
{
    s_led_mode = LED_MODE_SPEED_SWITCH;
    s_switch_timer_ms = 0u;
    s_target_speed = speed;

    switch (speed)
    {
        case SPEED_LOW:
            s_led1_level = LED_LEVEL_OFF;
            s_led2_level = LED_LEVEL_DIM;
            s_led3_level = LED_LEVEL_DIM;
            break;

        case SPEED_MID:
            s_led1_level = LED_LEVEL_DIM;
            s_led2_level = LED_LEVEL_OFF;
            s_led3_level = LED_LEVEL_DIM;
            break;

        case SPEED_HIGH:
            s_led1_level = LED_LEVEL_DIM;
            s_led2_level = LED_LEVEL_DIM;
            s_led3_level = LED_LEVEL_OFF;
            break;

        default:
            s_led1_level = LED_LEVEL_OFF;
            s_led2_level = LED_LEVEL_DIM;
            s_led3_level = LED_LEVEL_DIM;
            break;
    }
}

/* 全速运行时显示跑马灯 */
void Led_ShowBoostRunning(void)
{
    s_led_mode = LED_MODE_BOOST_RUNNING;
    s_boost_timer_ms = 0u;
    s_boost_index = 0u;

    s_led1_level = LED_LEVEL_FULL;
    s_led2_level = LED_LEVEL_DIM;
    s_led3_level = LED_LEVEL_DIM;
}

void Led_Task1ms(void)
{
    s_pwm_tick++;
    if (s_pwm_tick >= LED_PWM_PERIOD_MS)
    {
        s_pwm_tick = 0u;
    }

    switch (s_led_mode)
    {
        case LED_MODE_SPEED_SWITCH:
            if (s_switch_timer_ms < LED_SWITCH_BLINK_MS)
            {
                s_switch_timer_ms++;
            }
            else
            {
                s_led_mode = LED_MODE_NORMAL;
                Led_ApplySpeedPattern(s_target_speed);
            }
            break;

        case LED_MODE_BOOST_RUNNING:
            if (s_boost_timer_ms < LED_BOOST_STEP_MS)
            {
                s_boost_timer_ms++;
            }
            else
            {
                s_boost_timer_ms = 0u;
                s_boost_index++;

                if (s_boost_index >= 3u)
                {
                    s_boost_index = 0u;
                }
            }

            if (s_boost_index == 0u)
            {
                s_led1_level = LED_LEVEL_FULL;
                s_led2_level = LED_LEVEL_DIM;
                s_led3_level = LED_LEVEL_DIM;
            }
            else if (s_boost_index == 1u)
            {
                s_led1_level = LED_LEVEL_DIM;
                s_led2_level = LED_LEVEL_FULL;
                s_led3_level = LED_LEVEL_DIM;
            }
            else
            {
                s_led1_level = LED_LEVEL_DIM;
                s_led2_level = LED_LEVEL_DIM;
                s_led3_level = LED_LEVEL_FULL;
            }
            break;

        case LED_MODE_LOW_BATTERY:
            if (s_low_bat_timer_ms < LED_LOW_BAT_BLINK_MS)
            {
                s_low_bat_timer_ms++;
            }
            else
            {
                s_low_bat_timer_ms = 0u;
                s_low_bat_on = (uint8_t)!s_low_bat_on;
            }

            if (s_low_bat_on != 0u)
            {
                s_led1_level = LED_LEVEL_FULL;
                s_led2_level = LED_LEVEL_FULL;
                s_led3_level = LED_LEVEL_FULL;
            }
            else
            {
                s_led1_level = LED_LEVEL_OFF;
                s_led2_level = LED_LEVEL_OFF;
                s_led3_level = LED_LEVEL_OFF;
            }
            break;

        case LED_MODE_CHARGE_RUNNING:
        case LED_MODE_NORMAL:
        default:
            break;
    }

    Led_RefreshOutput();
}

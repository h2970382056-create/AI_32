#include "key.h"
#include "board_cfg.h"

/* 单个按键运行时对象 */
typedef struct
{
    uint8_t stable_level;
    uint8_t raw_level;
    uint16_t filter_cnt;

    uint16_t press_ms;
    uint8_t long_sent;

    uint8_t click_wait;
    uint16_t click_wait_ms;
} key_obj_t;

static key_obj_t s_key1;
static key_obj_t s_key2;
static key_obj_t s_key3;

static key_event_t s_q[KEY_EVT_Q_SIZE];
static uint8_t s_q_w = 0u;
static uint8_t s_q_r = 0u;

static uint8_t Key_ReadPin(uint16_t pin)
{
    return (GPIO_ReadInputDataBit(KEY_GPIO, pin) == Bit_SET) ? 1u : 0u;
}

static void Key_PushEvent(key_event_t evt)
{
    uint8_t next;

    next = (uint8_t)((s_q_w + 1u) % KEY_EVT_Q_SIZE);
    if (next == s_q_r)
    {
        return;
    }

    s_q[s_q_w] = evt;
    s_q_w = next;
}

/* 处理单击与双击共用逻辑 */
static void Key_HandleSingleOrDoubleClick(key_obj_t *k,
                                          key_event_t single_evt,
                                          key_event_t double_evt)
{
    if (k->click_wait == 0u)
    {
        k->click_wait = 1u;
        k->click_wait_ms = 0u;
    }
    else
    {
        k->click_wait = 0u;
        k->click_wait_ms = 0u;
        Key_PushEvent(double_evt);
        (void)single_evt;
    }
}

/* 1ms 处理一个按键 */
static void Key_ProcessOne(key_obj_t *k,
                           uint8_t raw_level,
                           key_event_t click_evt,
                           key_event_t double_evt,
                           key_event_t long_evt,
                           key_event_t press_evt,
                           key_event_t release_evt)
{
    if (raw_level != k->raw_level)
    {
        k->raw_level = raw_level;
        k->filter_cnt = 0u;
    }
    else
    {
        if (k->filter_cnt < KEY_FILTER_MS)
        {
            k->filter_cnt++;
        }
        else if (k->stable_level != raw_level)
        {
            k->stable_level = raw_level;

            if (k->stable_level == 0u)
            {
                k->press_ms = 0u;
                k->long_sent = 0u;

                if (press_evt != KEY_EVT_NONE)
                {
                    Key_PushEvent(press_evt);
                }
            }
            else
            {
                if ((k->long_sent == 0u) && (click_evt != KEY_EVT_NONE))
                {
                    if (double_evt != KEY_EVT_NONE)
                    {
                        Key_HandleSingleOrDoubleClick(k, click_evt, double_evt);
                    }
                    else
                    {
                        Key_PushEvent(click_evt);
                    }
                }

                if (release_evt != KEY_EVT_NONE)
                {
                    Key_PushEvent(release_evt);
                }
            }
        }
    }

    if (k->stable_level == 0u)
    {
        if (k->press_ms < 60000u)
        {
            k->press_ms++;
        }

        if ((k->long_sent == 0u) && (k->press_ms >= KEY_LONG_MS))
        {
            k->long_sent = 1u;
            if (long_evt != KEY_EVT_NONE)
            {
                Key_PushEvent(long_evt);
            }
        }
    }

    if (k->click_wait != 0u)
    {
        if (k->click_wait_ms < KEY_DOUBLE_MS)
        {
            k->click_wait_ms++;
        }
        else
        {
            k->click_wait = 0u;
            k->click_wait_ms = 0u;

            if (click_evt != KEY_EVT_NONE)
            {
                Key_PushEvent(click_evt);
            }
        }
    }
}

void Key_Init(void)
{
    GPIO_InitTypeDef gpio_init_structure;

    RCC_APB2PeriphClockCmd(KEY_GPIO_CLK, ENABLE);

    gpio_init_structure.GPIO_Pin = KEY_S1_PIN | KEY_S2_PIN | KEY_S3_PIN;
    gpio_init_structure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_GPIO, &gpio_init_structure);

    s_key1.stable_level = 1u;
    s_key1.raw_level = 1u;
    s_key2.stable_level = 1u;
    s_key2.raw_level = 1u;
    s_key3.stable_level = 1u;
    s_key3.raw_level = 1u;
}

void Key_Scan1ms(void)
{
    /* S1: 单击 / 双击 / 长按 */
    Key_ProcessOne(&s_key1,
                   Key_ReadPin(KEY_S1_PIN),
                   KEY_EVT_S1_CLICK,
                   KEY_EVT_S1_DOUBLE,
                   KEY_EVT_S1_LONG,
                   KEY_EVT_NONE,
                   KEY_EVT_NONE);

    /* S2: 单击 */
    Key_ProcessOne(&s_key2,
                   Key_ReadPin(KEY_S2_PIN),
                   KEY_EVT_S2_CLICK,
                   KEY_EVT_NONE,
                   KEY_EVT_NONE,
                   KEY_EVT_NONE,
                   KEY_EVT_NONE);

    /* S3: 按下 / 松开 */
    Key_ProcessOne(&s_key3,
                   Key_ReadPin(KEY_S3_PIN),
                   KEY_EVT_NONE,
                   KEY_EVT_NONE,
                   KEY_EVT_NONE,
                   KEY_EVT_S3_PRESS,
                   KEY_EVT_S3_RELEASE);
}

key_event_t Key_GetEvent(void)
{
    key_event_t evt;

    if (s_q_r == s_q_w)
    {
        return KEY_EVT_NONE;
    }

    evt = s_q[s_q_r];
    s_q_r = (uint8_t)((s_q_r + 1u) % KEY_EVT_Q_SIZE);

    return evt;
}

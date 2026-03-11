#ifndef __APP_SM_H
#define __APP_SM_H

#include "stm32f10x.h"

/* 主状态 */
typedef enum
{
    APP_STATE_STOP = 0,
    APP_STATE_RESET,
    APP_STATE_STANDBY,
    APP_STATE_RUN,
    APP_STATE_PAUSE,
    APP_STATE_OVER_CURRENT,
    APP_STATE_LOW_BATTERY,
    APP_STATE_CHARGE
} app_state_t;

/* 运行模式 */
typedef enum
{
    RUN_MODE_FWD = 0,
    RUN_MODE_REV,
    RUN_MODE_CYCLE
} run_mode_t;

/* 速度档位 */
typedef enum
{
    SPEED_LOW = 0,
    SPEED_MID,
    SPEED_HIGH
} speed_level_t;

/* 按键事件 */
typedef enum
{
    KEY_EVT_NONE = 0,
    KEY_EVT_S1_CLICK,
    KEY_EVT_S1_DOUBLE,
    KEY_EVT_S1_LONG,
    KEY_EVT_S2_CLICK,
    KEY_EVT_S3_PRESS,
    KEY_EVT_S3_RELEASE
} key_event_t;

/* 状态机上下文 */
typedef struct
{
    app_state_t state;
    app_state_t prev_state;

    run_mode_t run_mode;
    speed_level_t speed;

    uint8_t s3_force_fullspeed;
    uint8_t charge_online;
    uint8_t over_current;
    uint8_t low_battery;
    uint8_t low_battery_shutdown_lock;

    uint16_t battery_mv;
    uint16_t motor_current_adc;
    uint16_t reset_timeout_ms;
    uint16_t low_battery_timer_ms;
    uint16_t low_battery_confirm_ms;
    uint16_t over_current_confirm_ms;
    uint32_t standby_idle_ms;
    uint16_t cycle_timer_ms;

    uint16_t ocp_hiccup_timer_ms;
    uint8_t ocp_hiccup_run_flag;
} app_sm_t;

void AppSm_Init(app_sm_t *sm);
void AppSm_Task(app_sm_t *sm);
app_state_t AppSm_GetState(app_sm_t *sm);

#endif

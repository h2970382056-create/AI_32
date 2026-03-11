#include "app_sm.h"
#include "board_cfg.h"
#include "motor.h"
#include "led.h"
#include "key.h"
#include "bsp_input.h"

static void AppSm_ChangeState(app_sm_t *sm, app_state_t new_state);

static void AppSm_OnEnterStop(app_sm_t *sm);
static void AppSm_OnEnterReset(app_sm_t *sm);
static void AppSm_OnEnterStandby(app_sm_t *sm);
static void AppSm_OnEnterRun(app_sm_t *sm);
static void AppSm_OnEnterPause(app_sm_t *sm);
static void AppSm_OnEnterOverCurrent(app_sm_t *sm);
static void AppSm_OnEnterLowBattery(app_sm_t *sm);
static void AppSm_OnEnterCharge(app_sm_t *sm);

static void AppSm_StateStop(app_sm_t *sm, key_event_t evt);
static void AppSm_StateReset(app_sm_t *sm, key_event_t evt);
static void AppSm_StateStandby(app_sm_t *sm, key_event_t evt);
static void AppSm_StateRun(app_sm_t *sm, key_event_t evt);
static void AppSm_StatePause(app_sm_t *sm, key_event_t evt);
static void AppSm_StateOverCurrent(app_sm_t *sm, key_event_t evt);
static void AppSm_StateLowBattery(app_sm_t *sm, key_event_t evt);
static void AppSm_StateCharge(app_sm_t *sm, key_event_t evt);

static void AppSm_DoGlobalCheck(app_sm_t *sm);
static void AppSm_UpdateRunLogic(app_sm_t *sm);
static uint8_t AppSm_GetTargetDuty(const app_sm_t *sm);

/* 进入 STOP 状态 */
static void AppSm_OnEnterStop(app_sm_t *sm)
{
    (void)sm;

    Motor_Stop();
    Led_ShowStop();
}

/* 进入 RESET 状态 */
static void AppSm_OnEnterReset(app_sm_t *sm)
{
    sm->reset_timeout_ms = 0u;

    Motor_StartReset();
    Led_ShowReset();
}

/* 进入 STANDBY 状态 */
static void AppSm_OnEnterStandby(app_sm_t *sm)
{
    sm->standby_idle_ms = 0u;

    Motor_Stop();
    Led_ShowStandby();
}

/* 进入 RUN 状态 */
static void AppSm_OnEnterRun(app_sm_t *sm)
{
    sm->cycle_timer_ms = 0u;

    AppSm_UpdateRunLogic(sm);
    Led_ShowSpeedPattern(sm->speed);
}

/* 进入 PAUSE 状态 */
static void AppSm_OnEnterPause(app_sm_t *sm)
{
    (void)sm;

    Motor_Stop();
    Led_ShowPause();
}

/* 进入过流保护状态 */
static void AppSm_OnEnterOverCurrent(app_sm_t *sm)
{
    sm->ocp_hiccup_timer_ms = 0u;
    sm->ocp_hiccup_run_flag = 0u;

    Motor_Stop();
    Led_ShowOverCurrent();
}

/* 进入低压报警状态 */
static void AppSm_OnEnterLowBattery(app_sm_t *sm)
{
    sm->low_battery_timer_ms = 0u;
    sm->low_battery_confirm_ms = 0u;
    sm->over_current_confirm_ms = 0u;

    Motor_Stop();
    Led_ShowLowBattery();
}

/* 进入充电状态 */
static void AppSm_OnEnterCharge(app_sm_t *sm)
{
    (void)sm;

    Motor_Stop();
    Led_ShowCharge();
}

/* 统一状态切换入口 */
static void AppSm_ChangeState(app_sm_t *sm, app_state_t new_state)
{
    if (sm->state == new_state)
    {
        return;
    }

    sm->state = new_state;

    switch (sm->state)
    {
        case APP_STATE_STOP:
            AppSm_OnEnterStop(sm);
            break;

        case APP_STATE_RESET:
            AppSm_OnEnterReset(sm);
            break;

        case APP_STATE_STANDBY:
            AppSm_OnEnterStandby(sm);
            break;

        case APP_STATE_RUN:
            AppSm_OnEnterRun(sm);
            break;

        case APP_STATE_PAUSE:
            AppSm_OnEnterPause(sm);
            break;

        case APP_STATE_OVER_CURRENT:
            AppSm_OnEnterOverCurrent(sm);
            break;

        case APP_STATE_LOW_BATTERY:
            AppSm_OnEnterLowBattery(sm);
            break;

        case APP_STATE_CHARGE:
            AppSm_OnEnterCharge(sm);
            break;

        default:
            break;
    }
}

void AppSm_Init(app_sm_t *sm)
{
    sm->state = APP_STATE_STOP;
    sm->prev_state = APP_STATE_STOP;

    sm->run_mode = RUN_MODE_FWD;
    sm->speed = SPEED_LOW;

    sm->s3_force_fullspeed = 0u;
    sm->charge_online = 0u;
    sm->over_current = 0u;
    sm->low_battery = 0u;
    sm->low_battery_shutdown_lock = 0u;

    sm->battery_mv = 0u;
    sm->motor_current_adc = 0u;
    sm->reset_timeout_ms = 0u;
    sm->low_battery_timer_ms = 0u;
    sm->standby_idle_ms = 0u;
    sm->cycle_timer_ms = 0u;

    sm->ocp_hiccup_timer_ms = 0u;
    sm->ocp_hiccup_run_flag = 0u;

    AppSm_OnEnterStop(sm);
}

app_state_t AppSm_GetState(app_sm_t *sm)
{
    return sm->state;
}

/* 全局条件检查，优先处理充电、低压和过流 */
static void AppSm_DoGlobalCheck(app_sm_t *sm)
{
    sm->charge_online = Bsp_IsChargeOnline();
    sm->battery_mv = Bsp_GetBatteryMv();
    sm->motor_current_adc = Bsp_GetMotorCurrentAdc();

    if (sm->low_battery != 0u)
    {
        sm->low_battery_confirm_ms = 0u;
        if (sm->battery_mv >= BATTERY_LOW_RECOVER_MV)
        {
            sm->low_battery = 0u;
        }
    }
    else
    {
        if (sm->battery_mv <= BATTERY_LOW_THRESHOLD_MV)
        {
            if (sm->low_battery_confirm_ms < BATTERY_LOW_CONFIRM_MS)
            {
                sm->low_battery_confirm_ms++;
            }
            else
            {
                sm->low_battery = 1u;
            }
        }
        else
        {
            sm->low_battery_confirm_ms = 0u;
        }
    }

    if (sm->over_current != 0u)
    {
        sm->over_current_confirm_ms = 0u;
        if (sm->motor_current_adc <= MOTOR_CURR_OCP_RECOVER)
        {
            sm->over_current = 0u;
        }
    }
    else
    {
        if (sm->motor_current_adc >= MOTOR_CURR_OCP_THRESHOLD)
        {
            if (sm->over_current_confirm_ms < MOTOR_CURR_OCP_CONFIRM_MS)
            {
                sm->over_current_confirm_ms++;
            }
            else
            {
                sm->over_current = 1u;
            }
        }
        else
        {
            sm->over_current_confirm_ms = 0u;
        }
    }

    if ((sm->state == APP_STATE_CHARGE) && (sm->charge_online == 0u))
    {
        sm->low_battery_shutdown_lock = 1u;
        AppSm_ChangeState(sm, APP_STATE_STOP);
        return;
    }

    if (sm->charge_online != 0u)
    {
        sm->low_battery_shutdown_lock = 0u;

        if (sm->state != APP_STATE_CHARGE)
        {
            sm->prev_state = sm->state;
            AppSm_ChangeState(sm, APP_STATE_CHARGE);
        }
        return;
    }

    if ((sm->low_battery != 0u) &&
        (sm->low_battery_shutdown_lock == 0u) &&
        (sm->state != APP_STATE_LOW_BATTERY))
    {
        AppSm_ChangeState(sm, APP_STATE_LOW_BATTERY);
        return;
    }

    if ((sm->state == APP_STATE_RUN) && (sm->over_current != 0u))
    {
        AppSm_ChangeState(sm, APP_STATE_OVER_CURRENT);
    }
}

static uint8_t AppSm_GetTargetDuty(const app_sm_t *sm)
{
    switch (sm->speed)
    {
        case SPEED_LOW:
            return DUTY_LOW_PERCENT;

        case SPEED_MID:
            return DUTY_MID_PERCENT;

        case SPEED_HIGH:
            return DUTY_HIGH_PERCENT;

        default:
            return DUTY_LOW_PERCENT;
    }
}

/* 按当前模式刷新电机输出 */
static void AppSm_UpdateRunLogic(app_sm_t *sm)
{
    uint8_t duty;

    duty = AppSm_GetTargetDuty(sm);
    if (sm->s3_force_fullspeed != 0u)
    {
        duty = DUTY_HIGH_PERCENT;
    }

    Motor_SetDuty(duty);

    switch (sm->run_mode)
    {
        case RUN_MODE_FWD:
            Motor_RunForward();
            break;

        case RUN_MODE_REV:
            Motor_RunReverse();
            break;

        case RUN_MODE_CYCLE:
            break;

        default:
            Motor_Stop();
            break;
    }
}

static void AppSm_StateStop(app_sm_t *sm, key_event_t evt)
{
    (void)sm;

    if (evt == KEY_EVT_S1_LONG)
    {
        AppSm_ChangeState(sm, APP_STATE_RESET);
    }
}

static void AppSm_StateReset(app_sm_t *sm, key_event_t evt)
{
    (void)evt;

    if (Bsp_IsHallTriggered() != 0u)
    {
        Motor_Stop();
        AppSm_ChangeState(sm, APP_STATE_STANDBY);
        return;
    }

    if (sm->reset_timeout_ms < RESET_TIMEOUT_MS)
    {
        sm->reset_timeout_ms++;
    }
    else
    {
        Motor_Stop();
        AppSm_ChangeState(sm, APP_STATE_STANDBY);
    }
}

static void AppSm_StateStandby(app_sm_t *sm, key_event_t evt)
{
    if (evt == KEY_EVT_NONE)
    {
        if (sm->standby_idle_ms < STANDBY_TIMEOUT_MS)
        {
            sm->standby_idle_ms++;
        }
        else
        {
            AppSm_ChangeState(sm, APP_STATE_STOP);
        }
        return;
    }

    sm->standby_idle_ms = 0u;

    switch (evt)
    {
        case KEY_EVT_S1_CLICK:
            AppSm_ChangeState(sm, APP_STATE_RUN);
            break;

        case KEY_EVT_S1_LONG:
            AppSm_ChangeState(sm, APP_STATE_STOP);
            break;

        default:
            break;
    }
}

static void AppSm_StateRun(app_sm_t *sm, key_event_t evt)
{
    switch (evt)
    {
        case KEY_EVT_S1_CLICK:
            if (sm->run_mode == RUN_MODE_FWD)
            {
                sm->run_mode = RUN_MODE_REV;
            }
            else if (sm->run_mode == RUN_MODE_REV)
            {
                sm->run_mode = RUN_MODE_CYCLE;
            }
            else
            {
                sm->run_mode = RUN_MODE_FWD;
            }

            sm->cycle_timer_ms = 0u;
            AppSm_UpdateRunLogic(sm);
            break;

        case KEY_EVT_S1_DOUBLE:
            AppSm_ChangeState(sm, APP_STATE_PAUSE);
            break;

        case KEY_EVT_S1_LONG:
            AppSm_ChangeState(sm, APP_STATE_STOP);
            break;

        case KEY_EVT_S2_CLICK:
            if (sm->speed == SPEED_LOW)
            {
                sm->speed = SPEED_MID;
            }
            else if (sm->speed == SPEED_MID)
            {
                sm->speed = SPEED_HIGH;
            }
            else
            {
                sm->speed = SPEED_LOW;
            }

            AppSm_UpdateRunLogic(sm);
            Led_StartSpeedSwitchAnim(sm->speed);
            break;

        case KEY_EVT_S3_PRESS:
            sm->s3_force_fullspeed = 1u;
            AppSm_UpdateRunLogic(sm);
            Led_ShowBoostRunning();
            break;

        case KEY_EVT_S3_RELEASE:
            sm->s3_force_fullspeed = 0u;
            AppSm_UpdateRunLogic(sm);
            Led_ShowSpeedPattern(sm->speed);
            break;

        default:
            break;
    }

    if (sm->run_mode == RUN_MODE_CYCLE)
    {
        if (sm->cycle_timer_ms < CYCLE_MODE_PERIOD_MS)
        {
            sm->cycle_timer_ms++;
        }
        else
        {
            sm->cycle_timer_ms = 0u;
        }

        if (sm->s3_force_fullspeed != 0u)
        {
            Motor_SetDuty(DUTY_HIGH_PERCENT);
        }
        else
        {
            Motor_SetDuty(AppSm_GetTargetDuty(sm));
        }

        if (sm->cycle_timer_ms < CYCLE_MODE_HALF_MS)
        {
            Motor_RunForward();
        }
        else
        {
            Motor_RunReverse();
        }
    }
}

static void AppSm_StatePause(app_sm_t *sm, key_event_t evt)
{
    switch (evt)
    {
        case KEY_EVT_S1_CLICK:
            AppSm_ChangeState(sm, APP_STATE_RUN);
            break;

        case KEY_EVT_S1_LONG:
            AppSm_ChangeState(sm, APP_STATE_STOP);
            break;

        default:
            break;
    }
}

static void AppSm_StateOverCurrent(app_sm_t *sm, key_event_t evt)
{
    uint8_t duty;

    (void)evt;

    sm->over_current = Bsp_IsOverCurrent();
    if (sm->over_current == 0u)
    {
        AppSm_ChangeState(sm, APP_STATE_RUN);
        return;
    }

    if (sm->ocp_hiccup_run_flag == 0u)
    {
        if (sm->ocp_hiccup_timer_ms < OCP_HICCUP_STOP_MS)
        {
            sm->ocp_hiccup_timer_ms++;
        }
        else
        {
            sm->ocp_hiccup_timer_ms = 0u;
            sm->ocp_hiccup_run_flag = 1u;
        }

        Motor_Stop();
        Led_ShowOverCurrent();
        return;
    }

    if (sm->ocp_hiccup_timer_ms < OCP_HICCUP_RUN_MS)
    {
        sm->ocp_hiccup_timer_ms++;
    }
    else
    {
        sm->ocp_hiccup_timer_ms = 0u;
        sm->ocp_hiccup_run_flag = 0u;
    }

    duty = AppSm_GetTargetDuty(sm);
    if (sm->s3_force_fullspeed != 0u)
    {
        duty = DUTY_HIGH_PERCENT;
    }

    Motor_SetDuty(duty);

    switch (sm->run_mode)
    {
        case RUN_MODE_FWD:
            Motor_RunForward();
            break;

        case RUN_MODE_REV:
            Motor_RunReverse();
            break;

        case RUN_MODE_CYCLE:
            if (sm->cycle_timer_ms < CYCLE_MODE_PERIOD_MS)
            {
                sm->cycle_timer_ms++;
            }
            else
            {
                sm->cycle_timer_ms = 0u;
            }

            if (sm->cycle_timer_ms < CYCLE_MODE_HALF_MS)
            {
                Motor_RunForward();
            }
            else
            {
                Motor_RunReverse();
            }
            break;

        default:
            Motor_Stop();
            break;
    }

    Led_ShowOverCurrent();
}

static void AppSm_StateLowBattery(app_sm_t *sm, key_event_t evt)
{
    (void)evt;

    Motor_Stop();

    if (sm->low_battery_timer_ms < LOW_BAT_SHUTDOWN_DELAY_MS)
    {
        sm->low_battery_timer_ms++;
    }
    else
    {
        sm->low_battery_shutdown_lock = 1u;
        AppSm_ChangeState(sm, APP_STATE_STOP);
    }
}

static void AppSm_StateCharge(app_sm_t *sm, key_event_t evt)
{
    (void)sm;
    (void)evt;
}

void AppSm_Task(app_sm_t *sm)
{
    key_event_t evt;

    evt = Key_GetEvent();
    AppSm_DoGlobalCheck(sm);

    switch (sm->state)
    {
        case APP_STATE_STOP:
            AppSm_StateStop(sm, evt);
            break;

        case APP_STATE_RESET:
            AppSm_StateReset(sm, evt);
            break;

        case APP_STATE_STANDBY:
            AppSm_StateStandby(sm, evt);
            break;

        case APP_STATE_RUN:
            AppSm_StateRun(sm, evt);
            break;

        case APP_STATE_PAUSE:
            AppSm_StatePause(sm, evt);
            break;

        case APP_STATE_OVER_CURRENT:
            AppSm_StateOverCurrent(sm, evt);
            break;

        case APP_STATE_LOW_BATTERY:
            AppSm_StateLowBattery(sm, evt);
            break;

        case APP_STATE_CHARGE:
            AppSm_StateCharge(sm, evt);
            break;

        default:
            AppSm_ChangeState(sm, APP_STATE_STOP);
            break;
    }
}

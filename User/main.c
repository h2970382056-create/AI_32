#include "stm32f10x.h"
#include "board_cfg.h"
#include "app_sm.h"
#include "motor.h"
#include "key.h"
#include "led.h"
#include "bsp_input.h"

volatile uint8_t g_flag_1ms = 0u;
app_sm_t g_app;

/* 1ms 系统节拍中断 */
void SysTick_Handler(void)
{
    g_flag_1ms = 1u;
}

int main(void)
{
    SystemInit();

    /* 初始化板级外设 */
    Motor_Init();
    Key_Init();
    Led_Init();
    Bsp_InputInit();

    /* 配置 1ms 调度节拍 */
    SysTick_Config(SystemCoreClock / 1000u);

    /* 初始化应用状态机 */
    AppSm_Init(&g_app);

    while (1)
    {
        if (g_flag_1ms != 0u)
        {
            g_flag_1ms = 0u;

            Key_Scan1ms();
            Led_Task1ms();
            AppSm_Task(&g_app);
        }

        /* 需要时可在此添加后台任务 */
    }
}

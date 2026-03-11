#include "bsp_input.h"
#include "board_cfg.h"

void Bsp_InputInit(void)
{
    GPIO_InitTypeDef gpio_init_structure;

    /* 霍尔输入 */
    RCC_APB2PeriphClockCmd(HALL_GPIO_CLK, ENABLE);
    gpio_init_structure.GPIO_Pin = HALL_PIN;
    gpio_init_structure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(HALL_GPIO, &gpio_init_structure);

#if CHARGE_DET_ENABLE
    /* 充电检测输入 */
    RCC_APB2PeriphClockCmd(CHARGE_GPIO_CLK, ENABLE);
    gpio_init_structure.GPIO_Pin = CHARGE_PIN;
    gpio_init_structure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARGE_GPIO, &gpio_init_structure);
#endif

#if OCP_DET_ENABLE
    /* 过流检测输入 */
    RCC_APB2PeriphClockCmd(OCP_GPIO_CLK, ENABLE);
    gpio_init_structure.GPIO_Pin = OCP_PIN;
    gpio_init_structure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(OCP_GPIO, &gpio_init_structure);
#endif
}

uint8_t Bsp_IsHallTriggered(void)
{
    return (GPIO_ReadInputDataBit(HALL_GPIO, HALL_PIN) == HALL_ACTIVE_LEVEL) ? 1u : 0u;
}

uint8_t Bsp_IsChargeOnline(void)
{
#if CHARGE_DET_ENABLE
    return (GPIO_ReadInputDataBit(CHARGE_GPIO, CHARGE_PIN) == CHARGE_ACTIVE_LEVEL) ? 1u : 0u;
#else
    return 0u;
#endif
}

uint8_t Bsp_IsOverCurrent(void)
{
#if OCP_DET_ENABLE
    return (GPIO_ReadInputDataBit(OCP_GPIO, OCP_PIN) == OCP_ACTIVE_LEVEL) ? 1u : 0u;
#else
    return 0u;
#endif
}
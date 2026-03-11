#include "bsp_input.h"
#include "bsp_adc.h"
#include "board_cfg.h"

void Bsp_InputInit(void)
{
    GPIO_InitTypeDef gpio_init_structure;

    /* »ô¶ûÊäÈë */
    RCC_APB2PeriphClockCmd(HALL_GPIO_CLK, ENABLE);
    gpio_init_structure.GPIO_Pin = HALL_PIN;
    gpio_init_structure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(HALL_GPIO, &gpio_init_structure);

#if CHARGE_DET_ENABLE
    /* ³äµç¼ì²âÊäÈë */
    RCC_APB2PeriphClockCmd(CHARGE_GPIO_CLK, ENABLE);
    gpio_init_structure.GPIO_Pin = CHARGE_PIN;
    gpio_init_structure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(CHARGE_GPIO, &gpio_init_structure);
#endif

    Bsp_AdcInit();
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
    return (Bsp_GetMotorCurrentAdc() >= MOTOR_CURR_OCP_THRESHOLD) ? 1u : 0u;
}

uint16_t Bsp_GetMotorCurrentAdc(void)
{
    return Bsp_AdcReadMotorCurrent();
}

uint16_t Bsp_GetBatteryAdc(void)
{
    return Bsp_AdcReadBattery();
}

uint16_t Bsp_GetBatteryMv(void)
{
    return Bsp_AdcReadBatteryMv();

}

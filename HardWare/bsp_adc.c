#include "bsp_adc.h"
#include "board_cfg.h"

static uint8_t s_adc_inited = 0u;
static uint16_t s_motor_curr_filtered = 0u;
static uint16_t s_battery_filtered = 0u;
static uint8_t s_motor_curr_valid = 0u;
static uint8_t s_battery_valid = 0u;

/* 初始化 ADC1，用于电流和电池电压采样 */
void Bsp_AdcInit(void)
{
    GPIO_InitTypeDef gpio_init_structure;
    ADC_InitTypeDef adc_init_structure;

    RCC_APB2PeriphClockCmd(BSP_ADC_GPIO_CLK | BSP_ADC_CLK, ENABLE);
    RCC_ADCCLKConfig(BSP_ADC_RCC_ADCCLK_DIV);

    gpio_init_structure.GPIO_Pin = MOTOR_CURR_ADC_PIN | BATTERY_ADC_PIN;
    gpio_init_structure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(BSP_ADC_GPIO, &gpio_init_structure);

    ADC_DeInit(BSP_ADC);
    adc_init_structure.ADC_Mode = ADC_Mode_Independent;
    adc_init_structure.ADC_ScanConvMode = DISABLE;
    adc_init_structure.ADC_ContinuousConvMode = DISABLE;
    adc_init_structure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    adc_init_structure.ADC_DataAlign = ADC_DataAlign_Right;
    adc_init_structure.ADC_NbrOfChannel = 1u;
    ADC_Init(BSP_ADC, &adc_init_structure);

    ADC_Cmd(BSP_ADC, ENABLE);
    ADC_ResetCalibration(BSP_ADC);
    while (ADC_GetResetCalibrationStatus(BSP_ADC) != RESET)
    {
    }

    ADC_StartCalibration(BSP_ADC);
    while (ADC_GetCalibrationStatus(BSP_ADC) != RESET)
    {
    }

    s_adc_inited = 1u;
}

/* 单次采样指定通道 */
static uint16_t Bsp_AdcReadOnce(uint8_t channel)
{
    if (s_adc_inited == 0u)
    {
        Bsp_AdcInit();
    }

    ADC_RegularChannelConfig(BSP_ADC, channel, 1u, ADC_SampleTime_55Cycles5);
    ADC_ClearFlag(BSP_ADC, ADC_FLAG_EOC);
    ADC_SoftwareStartConvCmd(BSP_ADC, ENABLE);
    while (ADC_GetFlagStatus(BSP_ADC, ADC_FLAG_EOC) == RESET)
    {
    }

    return ADC_GetConversionValue(BSP_ADC);
}

/* 多次采样平均 */
static uint16_t Bsp_AdcReadAverage(uint8_t channel, uint8_t samples)
{
    uint32_t sum = 0u;
    uint8_t i;

    if (samples == 0u)
    {
        samples = 1u;
    }

    for (i = 0u; i < samples; i++)
    {
        sum += Bsp_AdcReadOnce(channel);
    }

    return (uint16_t)(sum / samples);
}

/* 多次采样并去掉一个最大值和一个最小值，减小尖峰干扰 */
static uint16_t Bsp_AdcReadFilteredSample(uint8_t channel, uint8_t samples)
{
    uint32_t sum = 0u;
    uint16_t value;
    uint16_t min_value = 0xFFFFu;
    uint16_t max_value = 0u;
    uint8_t i;

    if (samples < 3u)
    {
        return Bsp_AdcReadAverage(channel, samples);
    }

    for (i = 0u; i < samples; i++)
    {
        value = Bsp_AdcReadOnce(channel);
        sum += value;

        if (value < min_value)
        {
            min_value = value;
        }

        if (value > max_value)
        {
            max_value = value;
        }
    }

    sum -= min_value;
    sum -= max_value;

    return (uint16_t)(sum / (samples - 2u));
}

/* 简单一阶低通滤波，shift 越大响应越慢 */
static uint16_t Bsp_AdcLowPassFilter(uint16_t prev_value,
                                     uint16_t new_value,
                                     uint8_t filter_shift)
{
    uint32_t filtered;

    if (filter_shift == 0u)
    {
        return new_value;
    }

    filtered = ((uint32_t)prev_value * ((1u << filter_shift) - 1u)) + new_value;
    filtered >>= filter_shift;

    return (uint16_t)filtered;
}

uint16_t Bsp_AdcReadMotorCurrent(void)
{
    uint16_t sample;

    sample = Bsp_AdcReadFilteredSample(MOTOR_CURR_ADC_CHANNEL, MOTOR_CURR_ADC_SAMPLES);

    if (s_motor_curr_valid == 0u)
    {
        s_motor_curr_filtered = sample;
        s_motor_curr_valid = 1u;
    }
    else
    {
        s_motor_curr_filtered = Bsp_AdcLowPassFilter(s_motor_curr_filtered,
                                                     sample,
                                                     MOTOR_CURR_ADC_FILTER_SHIFT);
    }

    return s_motor_curr_filtered;
}

uint16_t Bsp_AdcReadBattery(void)
{
    uint16_t sample;

    sample = Bsp_AdcReadFilteredSample(BATTERY_ADC_CHANNEL, BATTERY_ADC_SAMPLES);

    if (s_battery_valid == 0u)
    {
        s_battery_filtered = sample;
        s_battery_valid = 1u;
    }
    else
    {
        s_battery_filtered = Bsp_AdcLowPassFilter(s_battery_filtered,
                                                  sample,
                                                  BATTERY_ADC_FILTER_SHIFT);
    }

    return s_battery_filtered;
}

uint16_t Bsp_AdcReadBatteryMv(void)
{
    uint32_t mv;

    mv = (uint32_t)Bsp_AdcReadBattery() * 3300u;
    mv /= 4095u;
    mv = (mv * BATTERY_DIVIDER_NUM) / BATTERY_DIVIDER_DEN;

    return (uint16_t)mv;
}

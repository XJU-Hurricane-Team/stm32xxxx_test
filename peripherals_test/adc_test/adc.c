#include "adc.h"

#include "FreeRTOS.h"
#include "task.h"

#include "logger.h"
#include "main.h"

#define LOG_TAG "ADC_TEST"

#define ADC_TEST_PERIOD_MS      2000U
#define ADC_TEST_TASK_STACK     512U
#define ADC_TEST_TASK_PRIO      3U

#define ADC_TEST_HANDLE         (&s_hadc)

static ADC_HandleTypeDef s_hadc;

static StackType_t s_task_stack[ADC_TEST_TASK_STACK];
static StaticTask_t s_task_tcb;
static TaskHandle_t s_task_handle = NULL;

static bool s_inited = false;

void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)
{
    RCC_PeriphCLKInitTypeDef clk = {0};

    if (hadc->Instance != ADC1)
    {
        return;
    }

    clk.PeriphClockSelection = RCC_PERIPHCLK_ADC12;
    clk.Adc12ClockSelection = RCC_ADC12CLKSOURCE_PLL;
    if (HAL_RCCEx_PeriphCLKConfig(&clk) != HAL_OK)
    {
        Error_Handler();
    }

    __HAL_RCC_ADC12_CLK_ENABLE();
}

void HAL_ADC_MspDeInit(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance != ADC1)
    {
        return;
    }

    __HAL_RCC_ADC12_CLK_DISABLE();
}

bool adc_read_channel(uint32_t channel, uint16_t *value)
{
    ADC_ChannelConfTypeDef config = {0};

    if (!s_inited || value == NULL)
    {
        return false;
    }

    config.Channel = channel;
    config.Rank = ADC_REGULAR_RANK_1;
    config.SamplingTime = ADC_SAMPLETIME_640CYCLES_5;
    config.SingleDiff = ADC_SINGLE_ENDED;
    config.OffsetNumber = ADC_OFFSET_NONE;
    config.Offset = 0U;

    if (HAL_ADC_ConfigChannel(ADC_TEST_HANDLE, &config) != HAL_OK)
    {
        return false;
    }

    if (HAL_ADC_Start(ADC_TEST_HANDLE) != HAL_OK)
    {
        return false;
    }

    if (HAL_ADC_PollForConversion(ADC_TEST_HANDLE, 100U) != HAL_OK)
    {
        (void)HAL_ADC_Stop(ADC_TEST_HANDLE);
        return false;
    }

    *value = (uint16_t)HAL_ADC_GetValue(ADC_TEST_HANDLE);

    (void)HAL_ADC_Stop(ADC_TEST_HANDLE);

    return true;
}

static void adc_test_task(void *argument)
{
    (void)argument;

    LOGT_I("adc test task started");

    for (;;)
    {
        uint16_t vrefint_raw = 0U;
        uint16_t ts_raw = 0U;

        if (!adc_read_channel(ADC_CHANNEL_VREFINT, &vrefint_raw) ||
            !adc_read_channel(ADC_CHANNEL_TEMPSENSOR_ADC1, &ts_raw))
        {
            LOGT_E("adc conversion failed");
            vTaskDelay(pdMS_TO_TICKS(ADC_TEST_PERIOD_MS));
            continue;
        }

        if (vrefint_raw == 0U)
        {
            LOGT_E("adc vrefint raw is 0");
            vTaskDelay(pdMS_TO_TICKS(ADC_TEST_PERIOD_MS));
            continue;
        }

        uint32_t vref_mv = (VREFINT_CAL_VREF * (uint32_t)(*VREFINT_CAL_ADDR)) /
                           vrefint_raw;

        int32_t cal1 = (int32_t)(*TEMPSENSOR_CAL1_ADDR);
        int32_t cal2 = (int32_t)(*TEMPSENSOR_CAL2_ADDR);
        int32_t temp_x10 = 0;

        if (cal2 != cal1)
        {
            temp_x10 = ((int32_t)ts_raw - cal1) * 1000 /
                           (cal2 - cal1) +
                       (TEMPSENSOR_CAL1_TEMP * 10);
        }

        LOGT_I("vrefint raw %u, vref %lu mV, temp raw %u, temp %ld.%ld C",
               vrefint_raw, (unsigned long)vref_mv, ts_raw,
               (long)(temp_x10 / 10), (long)(temp_x10 % 10));

        vTaskDelay(pdMS_TO_TICKS(ADC_TEST_PERIOD_MS));
    }
}

bool adc_test_init(void)
{
    if (s_inited)
    {
        return true;
    }

    s_hadc.Instance = ADC1;
    s_hadc.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV8;
    s_hadc.Init.Resolution = ADC_RESOLUTION_12B;
    s_hadc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    s_hadc.Init.GainCompensation = 0U;
    s_hadc.Init.ScanConvMode = ADC_SCAN_DISABLE;
    s_hadc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    s_hadc.Init.LowPowerAutoWait = DISABLE;
    s_hadc.Init.ContinuousConvMode = DISABLE;
    s_hadc.Init.NbrOfConversion = 1U;
    s_hadc.Init.DiscontinuousConvMode = DISABLE;
    s_hadc.Init.NbrOfDiscConversion = 1U;
    s_hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    s_hadc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    s_hadc.Init.SamplingMode = ADC_SAMPLING_MODE_NORMAL;
    s_hadc.Init.DMAContinuousRequests = DISABLE;
    s_hadc.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
    s_hadc.Init.OversamplingMode = DISABLE;

    if (HAL_ADC_Init(&s_hadc) != HAL_OK)
    {
        LOGT_E("adc init failed");
        return false;
    }

    if (HAL_ADCEx_Calibration_Start(&s_hadc, ADC_SINGLE_ENDED) != HAL_OK)
    {
        LOGT_E("adc calibration failed");
        return false;
    }

    s_inited = true;

    if (s_task_handle == NULL)
    {
        s_task_handle = xTaskCreateStatic(adc_test_task, "adc_test",
                                          ADC_TEST_TASK_STACK, NULL,
                                          ADC_TEST_TASK_PRIO,
                                          s_task_stack, &s_task_tcb);
        configASSERT(s_task_handle != NULL);
    }

    return true;
}

#include "i2c.h"

#include "FreeRTOS.h"
#include "task.h"

#include "logger.h"
#include "main.h"

#define LOG_TAG "I2C_TEST"

#define I2C_TEST_PERIOD_MS      3000U
#define I2C_TEST_TASK_STACK     512U
#define I2C_TEST_TASK_PRIO      3U

#define I2C_TEST_HANDLE         (&s_hi2c)

#define I2C_TEST_ADDR_FIRST     0x08U
#define I2C_TEST_ADDR_LAST      0x77U

/*
 * 100 kHz standard mode timing for I2C kernel clock = PCLK1 = 170 MHz
 * PRESC = 15, SCLDEL = 4, SDADEL = 2, SCLH = 49, SCLL = 56
 */
#define I2C_TEST_TIMING_100K    0xF0423138UL

static I2C_HandleTypeDef s_hi2c;

static StackType_t s_task_stack[I2C_TEST_TASK_STACK];
static StaticTask_t s_task_tcb;
static TaskHandle_t s_task_handle = NULL;

static bool s_inited = false;

void HAL_I2C_MspInit(I2C_HandleTypeDef *hi2c)
{
    GPIO_InitTypeDef gpio = {0};
    RCC_PeriphCLKInitTypeDef clk = {0};

    if (hi2c->Instance != I2C1)
    {
        return;
    }

    clk.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
    clk.I2c1ClockSelection = RCC_I2C1CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&clk) != HAL_OK)
    {
        Error_Handler();
    }

    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_8 | GPIO_PIN_9;
    gpio.Mode = GPIO_MODE_AF_OD;
    gpio.Pull = GPIO_PULLUP;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &gpio);
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef *hi2c)
{
    if (hi2c->Instance != I2C1)
    {
        return;
    }

    __HAL_RCC_I2C1_CLK_DISABLE();
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_8 | GPIO_PIN_9);
}

bool i2c_probe(uint8_t addr7)
{
    if (!s_inited || addr7 > 0x7FU)
    {
        return false;
    }

    return HAL_I2C_IsDeviceReady(I2C_TEST_HANDLE, (uint16_t)(addr7 << 1),
                                 2U, 10U) == HAL_OK;
}

bool i2c_read_reg(uint8_t addr7, uint8_t reg, uint8_t *buf, size_t len)
{
    if (!s_inited || buf == NULL || len == 0U)
    {
        return false;
    }

    return HAL_I2C_Mem_Read(I2C_TEST_HANDLE, (uint16_t)(addr7 << 1), reg,
                            I2C_MEMADD_SIZE_8BIT, buf, (uint16_t)len,
                            100U) == HAL_OK;
}

bool i2c_write_reg(uint8_t addr7, uint8_t reg, const void *buf, size_t len)
{
    if (!s_inited || buf == NULL || len == 0U)
    {
        return false;
    }

    return HAL_I2C_Mem_Write(I2C_TEST_HANDLE, (uint16_t)(addr7 << 1), reg,
                             I2C_MEMADD_SIZE_8BIT, (uint8_t *)buf, (uint16_t)len,
                             100U) == HAL_OK;
}

static void i2c_test_task(void *argument)
{
    (void)argument;

    LOGT_I("i2c test task started, scanning 0x%02X-0x%02X",
           I2C_TEST_ADDR_FIRST, I2C_TEST_ADDR_LAST);

    for (;;)
    {
        uint8_t found = 0U;

        for (uint8_t addr = I2C_TEST_ADDR_FIRST; addr <= I2C_TEST_ADDR_LAST;
             addr++)
        {
            if (i2c_probe(addr))
            {
                LOGT_I("i2c device found: 0x%02X", addr);
                found++;
            }
        }

        if (found == 0U)
        {
            LOGT_W("i2c scan done, no device found");
        }
        else
        {
            LOGT_I("i2c scan done, %u device(s) found", found);
        }

        vTaskDelay(pdMS_TO_TICKS(I2C_TEST_PERIOD_MS));
    }
}

bool i2c_test_init(void)
{
    if (s_inited)
    {
        return true;
    }

    s_hi2c.Instance = I2C1;
    s_hi2c.Init.Timing = I2C_TEST_TIMING_100K;
    s_hi2c.Init.OwnAddress1 = 0U;
    s_hi2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    s_hi2c.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    s_hi2c.Init.OwnAddress2 = 0U;
    s_hi2c.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    s_hi2c.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    s_hi2c.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&s_hi2c) != HAL_OK)
    {
        LOGT_E("i2c init failed");
        return false;
    }

    s_inited = true;

    if (s_task_handle == NULL)
    {
        s_task_handle = xTaskCreateStatic(i2c_test_task, "i2c_test",
                                          I2C_TEST_TASK_STACK, NULL,
                                          I2C_TEST_TASK_PRIO,
                                          s_task_stack, &s_task_tcb);
        configASSERT(s_task_handle != NULL);
    }

    return true;
}

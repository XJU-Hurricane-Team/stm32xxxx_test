#include "spi.h"

#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "logger.h"
#include "main.h"

#define LOG_TAG "SPI_TEST"

#define SPI_TEST_PERIOD_MS      2000U
#define SPI_TEST_TASK_STACK     512U
#define SPI_TEST_TASK_PRIO      3U

#define SPI_TEST_HANDLE         (&s_hspi)

#define SPI_CS_GPIO_Port        GPIOE
#define SPI_CS_Pin              GPIO_PIN_11

#define SPI_TEST_LEN            8U

static SPI_HandleTypeDef s_hspi;

static StackType_t s_task_stack[SPI_TEST_TASK_STACK];
static StaticTask_t s_task_tcb;
static TaskHandle_t s_task_handle = NULL;

static bool s_inited = false;

void HAL_SPI_MspInit(SPI_HandleTypeDef *hspi)
{
    GPIO_InitTypeDef gpio = {0};

    if (hspi->Instance != SPI1)
    {
        return;
    }

    __HAL_RCC_SPI1_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    gpio.Pin = GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(GPIOE, &gpio);

    HAL_GPIO_WritePin(SPI_CS_GPIO_Port, SPI_CS_Pin, GPIO_PIN_SET);
    gpio.Pin = SPI_CS_Pin;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Alternate = 0U;
    HAL_GPIO_Init(SPI_CS_GPIO_Port, &gpio);
}

void HAL_SPI_MspDeInit(SPI_HandleTypeDef *hspi)
{
    if (hspi->Instance != SPI1)
    {
        return;
    }

    __HAL_RCC_SPI1_CLK_DISABLE();
    HAL_GPIO_DeInit(GPIOE, GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 |
                              SPI_CS_Pin);
}

size_t spi_transfer(const void *tx, void *rx, size_t len)
{
    if (!s_inited || tx == NULL || rx == NULL || len == 0U)
    {
        return 0U;
    }

    HAL_GPIO_WritePin(SPI_CS_GPIO_Port, SPI_CS_Pin, GPIO_PIN_RESET);

    HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(
        SPI_TEST_HANDLE, (uint8_t *)tx, (uint8_t *)rx, (uint16_t)len, 100U);

    HAL_GPIO_WritePin(SPI_CS_GPIO_Port, SPI_CS_Pin, GPIO_PIN_SET);

    return (status == HAL_OK) ? len : 0U;
}

static void spi_test_task(void *argument)
{
    (void)argument;

    uint8_t tx[SPI_TEST_LEN] = {0x55U, 0xAAU, 0x01U, 0x02U,
                                0x80U, 0x7FU, 0x00U, 0xFFU};
    uint8_t rx[SPI_TEST_LEN] = {0};

    LOGT_I("spi test task started");

    for (;;)
    {
        for (size_t i = 0U; i < SPI_TEST_LEN; i++)
        {
            rx[i] = 0U;
        }

        size_t len = spi_transfer(tx, rx, SPI_TEST_LEN);

        char line[SPI_TEST_LEN * 3U + 1U];
        for (size_t i = 0U; i < SPI_TEST_LEN; i++)
        {
            (void)snprintf(&line[i * 2U], 3U, "%02X", rx[i]);
        }
        line[SPI_TEST_LEN * 2U] = '\0';

        if (len == SPI_TEST_LEN)
        {
            bool loopback = (memcmp(tx, rx, SPI_TEST_LEN) == 0);

            LOGT_I("tx %02X %02X %02X %02X %02X %02X %02X %02X, rx %s (%s)",
                   tx[0], tx[1], tx[2], tx[3], tx[4], tx[5], tx[6], tx[7],
                   line, loopback ? "loopback ok" : "no loopback");
        }
        else
        {
            LOGT_E("spi transfer failed");
        }

        vTaskDelay(pdMS_TO_TICKS(SPI_TEST_PERIOD_MS));
    }
}

bool spi_test_init(void)
{
    if (s_inited)
    {
        return true;
    }

    s_hspi.Instance = SPI1;
    s_hspi.Init.Mode = SPI_MODE_MASTER;
    s_hspi.Init.Direction = SPI_DIRECTION_2LINES;
    s_hspi.Init.DataSize = SPI_DATASIZE_8BIT;
    s_hspi.Init.CLKPolarity = SPI_POLARITY_LOW;
    s_hspi.Init.CLKPhase = SPI_PHASE_1EDGE;
    s_hspi.Init.NSS = SPI_NSS_SOFT;
    s_hspi.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
    s_hspi.Init.FirstBit = SPI_FIRSTBIT_MSB;
    s_hspi.Init.TIMode = SPI_TIMODE_DISABLE;
    s_hspi.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    s_hspi.Init.CRCPolynomial = 7U;
    s_hspi.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
    s_hspi.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;

    if (HAL_SPI_Init(&s_hspi) != HAL_OK)
    {
        LOGT_E("spi init failed");
        return false;
    }

    s_inited = true;

    if (s_task_handle == NULL)
    {
        s_task_handle = xTaskCreateStatic(spi_test_task, "spi_test",
                                          SPI_TEST_TASK_STACK, NULL,
                                          SPI_TEST_TASK_PRIO,
                                          s_task_stack, &s_task_tcb);
        configASSERT(s_task_handle != NULL);
    }

    return true;
}

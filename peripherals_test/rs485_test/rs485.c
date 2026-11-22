#include "rs485.h"

#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "logger.h"
#include "main.h"
#include "usart.h"
#include "usart_ex.h"

void uart_dmarx_idle_callback(UART_HandleTypeDef *huart);

#define LOG_TAG "RS485"

#define RS485_UART              (&huart3)
#define RS485_DE_HIGH()         HAL_GPIO_WritePin(RS485_EX_GPIO_Port, RS485_EX_Pin, GPIO_PIN_SET)
#define RS485_DE_LOW()          HAL_GPIO_WritePin(RS485_EX_GPIO_Port, RS485_EX_Pin, GPIO_PIN_RESET)

#define RS485_TEST_PERIOD_MS    1000U

#define RS485_TEST_TASK_STACK   512U
#define RS485_TEST_TASK_PRIO    3U

static StackType_t s_task_stack[RS485_TEST_TASK_STACK];
static StaticTask_t s_task_tcb;
static TaskHandle_t s_task_handle = NULL;

static bool s_inited = false;

static void rs485_test_task(void *argument)
{
    (void)argument;

    uint8_t rx[64];
    char line[65];
    uint32_t count = 0U;

    LOGT_I("rs485 test task started");

    for (;;)
    {
        char tx[32];
        int tx_len = snprintf(tx, sizeof(tx), "hello rs485 %lu\r\n",
                              (unsigned long)count++);
        if (tx_len > 0)
        {
            rs485_write(tx, (size_t)tx_len);
        }

        vTaskDelay(pdMS_TO_TICKS(50));

        size_t rx_len = rs485_read(rx, sizeof(rx) - 1U);
        if (rx_len > 0U)
        {
            size_t show_len = rx_len;
            if (show_len > sizeof(line) - 1U)
            {
                show_len = sizeof(line) - 1U;
            }

            for (size_t i = 0U; i < show_len; i++)
            {
                line[i] = (rx[i] >= 0x20U && rx[i] < 0x7FU) ? (char)rx[i] : '.';
            }
            line[show_len] = '\0';

            LOGT_I("rx %lu bytes: %s", (unsigned long)rx_len, line);
        }

        vTaskDelay(pdMS_TO_TICKS(RS485_TEST_PERIOD_MS));
    }
}

size_t rs485_write(const void *data, size_t len)
{
    if (!s_inited || data == NULL || len == 0U)
    {
        return 0U;
    }

    const uint8_t *bytes = (const uint8_t *)data;
    size_t done = 0U;

    RS485_DE_HIGH();

    while (done < len)
    {
        uint32_t written = uart_dmatx_write(RS485_UART, &bytes[done], len - done);
        if (written == 0U)
        {
            break;
        }

        uint32_t sent = uart_dmatx_send(RS485_UART);
        if (sent == 0U)
        {
            break;
        }

        done += sent;
    }

    while (__HAL_UART_GET_FLAG(RS485_UART, UART_FLAG_TC) == RESET)
    {
    }

    RS485_DE_LOW();

    return done;
}

size_t rs485_read(void *buf, size_t len)
{
    if (!s_inited || buf == NULL || len == 0U)
    {
        return 0U;
    }

    return uart_dmarx_read(RS485_UART, buf, len);
}

bool rs485_test_init(void)
{
    if (s_inited)
    {
        return true;
    }

    RS485_DE_LOW();

    uart_ex_init(RS485_UART);

    __HAL_UART_CLEAR_IDLEFLAG(RS485_UART);
    __HAL_UART_ENABLE_IT(RS485_UART, UART_IT_IDLE);

    s_inited = true;

    if (s_task_handle == NULL)
    {
        s_task_handle = xTaskCreateStatic(rs485_test_task, "rs485_test",
                                          RS485_TEST_TASK_STACK, NULL,
                                          RS485_TEST_TASK_PRIO,
                                          s_task_stack, &s_task_tcb);
        configASSERT(s_task_handle != NULL);
    }

    return true;
}

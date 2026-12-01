#include "logger_port.h"
#include "logger.h"
#include "usart.h"
#include "usart_ex.h"

/* 示例：

size_t uart_write(const char *data, size_t len, void *ctx)
{
    UART_HandleTypeDef *huart = (UART_HandleTypeDef *)ctx;

    if (huart == NULL || data == NULL || len == 0U)
    {
        return 0U;
    }

    if (len > (size_t)UINT16_MAX)
    {
        len = (size_t)UINT16_MAX;
    }

    if (HAL_UART_Transmit(huart, (uint8_t *)data, (uint16_t)len, HAL_MAX_DELAY) != HAL_OK)
    {
        return 0U;
    }

    return len;
}

bool logger_port_uart_init(UART_HandleTypeDef *huart)
{
    if (huart == NULL)
    {
        return false;
    }

    return logger_register_write(uart_write, huart);
}

*/

#define huart huart_debug

bool logger_port_init(void)
{
    uart_ex_init(&huart);
    return logger_register_write(logger_write, &huart);
}

size_t logger_write(const char *data, size_t len, void *ctx)
{
    (void)ctx;
    size_t size = uart_dmatx_write(&huart, data, len);
    uart_dmatx_send(&huart);
    return size;
}
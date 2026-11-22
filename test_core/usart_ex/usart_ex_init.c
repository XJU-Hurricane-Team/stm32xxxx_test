/**
 * @file usart_ex_init.c
 * @author Deadline039 PickingChip
 * @brief One-click UART RX/TX initialization entry.
 * @version 0.2
 * @date 2026-03-17
 *
 * @copyright Copyright (c) 2026
 *
 */

#include "usart_ex.h"
#include "usart_ex_init.h"

/**
 * @brief Initialize the UART promote functions.
 *
 * @param huart The handle of UART.
 */
void uart_ex_init(UART_HandleTypeDef *huart) {
    uart_ex_rx_init(huart);
    uart_ex_tx_init(huart);
}

/**
 * @brief Deinitialize the UART promote functions.
 *
 * @param huart The handle of UART.
 */
void uart_ex_deinit(UART_HandleTypeDef *huart) {
    uart_ex_rx_deinit(huart);
    uart_ex_tx_deinit(huart);
}

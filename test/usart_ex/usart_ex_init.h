#ifndef USART_EX_INTERNAL_H
#define USART_EX_INTERNAL_H

#include "usart_ex.h"

#define UART_EX_FMT_BUF_SIZE 256U

void uart_ex_rx_init(UART_HandleTypeDef *huart);
void uart_ex_rx_deinit(UART_HandleTypeDef *huart);
void uart_ex_tx_init(UART_HandleTypeDef *huart);
void uart_ex_tx_deinit(UART_HandleTypeDef *huart);

#endif /* USART_EX_INTERNAL_H */

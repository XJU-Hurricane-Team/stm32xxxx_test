/**
 * @file usart_tx.c
 * @author Deadline039 PickingChip
 * @brief UART TX (DMA / blocking) implementation.
 * @version 0.2
 * @date 2026-03-17
 *
 * @copyright Copyright (c) 2026
 *
 */

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "usart_ex.h"
#include "usart_ex_init.h"

/*****************************************************************************
 * @defgroup Private types and variables of UART TX.
 * @{
 */

/**
 * @brief Send buf of UART.
 */
typedef struct {
    uint8_t *send_buf; /*!< Send data buf.                                  */
    uint32_t head_ptr; /*!< Pointer of send buf to control the length of DMA
                            transfer.                                       */
    size_t buf_size;   /*!< The size of buffer. Prevent overflow.           */
} uart_tx_buf_t;

#if LPUART1_TX_DMA
static uart_tx_buf_t lpuart1_tx_buf = {.buf_size = LPUART1_TX_DMA_BUF_SIZE};
#endif /* LPUART1_TX_DMA */

#if USART1_TX_DMA
static uart_tx_buf_t usart1_tx_buf = {.buf_size = USART1_TX_DMA_BUF_SIZE};
#endif /* USART1_TX_DMA */

#if USART2_TX_DMA
static uart_tx_buf_t usart2_tx_buf = {.buf_size = USART2_TX_DMA_BUF_SIZE};
#endif /* USART2_TX_DMA */

#if USART3_TX_DMA
static uart_tx_buf_t usart3_tx_buf = {.buf_size = USART3_TX_DMA_BUF_SIZE};
#endif /* USART3_TX_DMA */

#if UART4_TX_DMA
static uart_tx_buf_t uart4_tx_buf = {.buf_size = UART4_TX_DMA_BUF_SIZE};
#endif /* UART4_TX_DMA */

#if UART5_TX_DMA
static uart_tx_buf_t uart5_tx_buf = {.buf_size = UART5_TX_DMA_BUF_SIZE};
#endif /* UART5_TX_DMA */

/* The buf of `uart_printf`. */
static char uart_ex_tx_buffer[UART_EX_FMT_BUF_SIZE];

/**
 * @}
 */

/*****************************************************************************
 * @defgroup Private functions of UART TX.
 * @{
 */

/**
 * @brief Identify the UART transmit buffer by handle.
 *
 * @param huart The handle of UART
 * @return The point of UART tx buffer.
 */
static uart_tx_buf_t *uart_tx_identify(UART_HandleTypeDef *huart) {
    switch ((uintptr_t)(huart->Instance)) {
#if LPUART1_TX_DMA
        case LPUART1_BASE: {
            return &lpuart1_tx_buf;
        }
#endif /* LPUART1_TX_DMA */

#if USART1_TX_DMA
        case USART1_BASE: {
            return &usart1_tx_buf;
        }
#endif /* USART1_TX_DMA */

#if USART2_TX_DMA
        case USART2_BASE: {
            return &usart2_tx_buf;
        }
#endif /* USART2_TX_DMA */

#if USART3_TX_DMA
        case USART3_BASE: {
            return &usart3_tx_buf;
        }
#endif /* USART3_TX_DMA */

#if UART4_TX_DMA
        case UART4_BASE: {
            return &uart4_tx_buf;
        }
#endif /* UART4_TX_DMA */

#if UART5_TX_DMA
        case UART5_BASE: {
            return &uart5_tx_buf;
        }
#endif /* UART5_TX_DMA */

        default: {
        } break;
    }

    return NULL;
}

/**
 * @}
 */

/*****************************************************************************
 * @defgroup Public UART TX functions.
 * @{
 */

/**
 * @brief Initialize the UART DMA Tx.
 *
 * @param huart The handle of UART.
 */
void uart_ex_tx_init(UART_HandleTypeDef *huart) {
    bool tx_init_flag = false;

    if (((huart->gState) & HAL_UART_STATE_READY) == 0) {
        /* The UART is not inited. */
        Error_Handler();
    }

    switch ((uint32_t)huart->Instance) {
        case (uint32_t)LPUART1: {
            tx_init_flag = LPUART1_TX_DMA;
        } break;
        case (uint32_t)USART1: {
            tx_init_flag = USART1_TX_DMA;
        } break;
        case (uint32_t)USART2: {
            tx_init_flag = USART2_TX_DMA;
        } break;
        case (uint32_t)USART3: {
            tx_init_flag = USART3_TX_DMA;
        } break;
        case (uint32_t)UART4: {
            tx_init_flag = UART4_TX_DMA;
        } break;
        case (uint32_t)UART5: {
            tx_init_flag = UART5_TX_DMA;
        } break;
        default:
            break;
    }

    if (tx_init_flag) {
        uart_tx_buf_t *uart_tx_buf = uart_tx_identify(huart);

        if (huart->hdmatx != NULL && uart_tx_buf != NULL) {
            uart_tx_buf->send_buf = malloc(uart_tx_buf->buf_size);
        } else {
            Error_Handler();
        }
    }
}

/**
 * @brief Deinitialize the UART DMA Tx.
 *
 * @param huart The handle of UART.
 */
void uart_ex_tx_deinit(UART_HandleTypeDef *huart) {
    if (((huart->gState) & HAL_UART_STATE_READY) == 0) {
        /* The UART is not inited. */
        Error_Handler();
    }

    if (huart->hdmatx != NULL) {
        uart_tx_buf_t *uart_tx_buf = uart_tx_identify(huart);
        if (uart_tx_buf != NULL) {
            HAL_DMA_Abort(huart->hdmatx);
            free(uart_tx_buf->send_buf);
        }
    } else {
        Error_Handler();
    }
}

/**
 * @brief Formatted print to the UART.
 *
 * @param huart The handle of UART.
 * @param __format The string with format.
 * @return The number of characters that would have been written in the
 *         array, not counting the terminating null character.
 */
int uart_printf(UART_HandleTypeDef *huart, const char *__format, ...) {
    int res;
    uint16_t len;
    va_list ap;

    if (((huart->gState) & HAL_UART_STATE_READY) == 0) {
        /* The UART is not inited. */
        return 0;
    }

    /* Wait for last transfer end. */
    while (__HAL_UART_GET_FLAG(huart, UART_FLAG_TC) == RESET)
        ;

    va_start(ap, __format);
    res = vsnprintf(uart_ex_tx_buffer, sizeof(uart_ex_tx_buffer), __format, ap);
    va_end(ap);

    len = strlen(uart_ex_tx_buffer);

    if (huart->hdmatx != NULL) {
        HAL_UART_Transmit_DMA(huart, (uint8_t *)uart_ex_tx_buffer, len);
    } else {
        HAL_UART_Transmit(huart, (uint8_t *)uart_ex_tx_buffer, len, 1000);
    }

    return res;
}

/**
 * @brief Write the transmit data to the buffer.
 *
 * @param huart The handle of UART.
 * @param data The data will be write.
 * @param len The data length will be written.
 * @return The length that be written.
 */
uint32_t uart_dmatx_write(UART_HandleTypeDef *huart, const void *data,
                          size_t len) {
    if ((data == NULL) || (len == 0)) {
        return 0;
    }

    uart_tx_buf_t *send_tx_buf = uart_tx_identify(huart);
    if (send_tx_buf == NULL) {
        return 0;
    }

    /* Get the remain length of buffer. */
    uint32_t buf_remain = send_tx_buf->buf_size - send_tx_buf->head_ptr;

    /* Prevent overflow. */
    if (buf_remain < len) {
        memcpy(send_tx_buf->send_buf + send_tx_buf->head_ptr, data, buf_remain);
        send_tx_buf->head_ptr += buf_remain;
        return buf_remain;
    } else {
        memcpy(send_tx_buf->send_buf + send_tx_buf->head_ptr, data, len);
        send_tx_buf->head_ptr += len;
        return len;
    }
}

/**
 * @brief Transmit the data in the buf.
 *
 * @param huart The handle of UART.
 * @return The length which is succeed transmitted.
 * @note If you want transmit data, using `uart_dmatx_write` before.
 *       If you have huge continous data to transmit, we recommand use
 *       `HAL_UART_Transmit_DMA()`.
 */
uint32_t uart_dmatx_send(UART_HandleTypeDef *huart) {
    uart_tx_buf_t *send_tx_buf = uart_tx_identify(huart);
    if (send_tx_buf == NULL) {
        return 0;
    }

    if (huart->hdmatx == NULL) {
        return 0;
    }

    uint32_t len = send_tx_buf->head_ptr;
    if (len == 0) {
        return 0;
    }

    /* Wait for last transfer end, so the UART is READY for a new one. */
    while (huart->gState != HAL_UART_STATE_READY) {
    }

    if (HAL_UART_Transmit_DMA(huart, send_tx_buf->send_buf, (uint16_t)len) !=
        HAL_OK) {
        send_tx_buf->head_ptr = 0;
        return 0;
    }

    /* Wait for this transfer end before releasing the buffer, otherwise the
     * next uart_dmatx_write would overwrite data still being transmitted. */
    while (huart->gState != HAL_UART_STATE_READY) {
    }

    send_tx_buf->head_ptr = 0;
    return len;
}

/**
 * @brief Resize the send buf of UART.
 *
 * @param huart The handle of UART
 * @param size New size
 * @return Resize message:
 * @retval - 0: Success
 * @retval - 1: This uart not enable DMA Tx.
 * @retval - 2: No free memory to allocate.
 * @retval - 3: This uart is busy now.
 * @retval - 4: Parameter error, size can't be 0.
 */
uint8_t uart_dmatx_resize_buf(UART_HandleTypeDef *huart, uint32_t size) {
    if (size == 0) {
        return 4;
    }

    uart_tx_buf_t *send_tx_buf = uart_tx_identify(huart);
    if (send_tx_buf == NULL) {
        return 1;
    }

    if ((huart->gState) & (HAL_UART_STATE_BUSY_TX | HAL_UART_STATE_BUSY) &
        ~HAL_UART_STATE_READY) {
        /* The UART is busy. */
        return 3;
    }

    /* The UART is uninitialized, just adjust the size. */
    if (huart->hdmatx == NULL) {
        send_tx_buf->buf_size = size;
        return 0;
    }

    uint8_t *new_ptr = realloc(send_tx_buf->send_buf, size);

    if (new_ptr == NULL) {
        return 2;
    }

    send_tx_buf->send_buf = new_ptr;
    send_tx_buf->buf_size = size;

    return 0;
}

/**
 * @brief Get the buffer size of UART DMA Tx.
 *
 * @param huart The handle of UART.
 * @return The size of UART DMA Tx buf.
 */
uint32_t uart_dmatx_get_buf_size(UART_HandleTypeDef *huart) {
    uart_tx_buf_t *uart_tx_buf = uart_tx_identify(huart);

    if (uart_tx_buf == NULL) {
        return 0;
    }

    return uart_tx_buf->buf_size;
}

/**
 * @}
 */

/*****************************************************************************
 * @defgroup UART TX interrupt callbacks.
 * @{
 */

#if USE_HAL_UART_REGISTER_CALLBACKS == 0

__weak void unitree_uart_tx_cplt_callback(UART_HandleTypeDef *huart) {
    (void)huart;
}

/**
 * @brief Tx Transfer completed callbacks.
 *
 * @param huart The handle of UART.
 */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
    unitree_uart_tx_cplt_callback(huart);
}

#endif /* USE_HAL_UART_REGISTER_CALLBACKS == 0 */

/**
 * @}
 */

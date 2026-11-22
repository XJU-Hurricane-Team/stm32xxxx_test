/**
 * @file usart_rx.c
 * @author Deadline039 PickingChip
 * @brief UART RX (DMA / blocking) implementation.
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

#include "ring_fifo.h"
#include "usart_ex.h"
#include "usart_ex_init.h"

/*****************************************************************************
 * @defgroup Private types and variables of UART RX.
 * @{
 */

/**
 * @brief Receive fifo of UART.
 */
typedef struct {
    ring_fifo_t *rx_fifo; /*!< Receive fifo.                 */
    uint8_t *rx_fifo_buf; /*!< The storage area of fifo.     */
    uint8_t *recv_buf;    /*!< Data buf of DMA to transfer.  */
    uint32_t head_ptr;    /*!< Pointer of receive buf to
                               control the DMA receive.      */
    uint32_t buf_size;    /*!< Size of `recv_buf`.           */
    uint32_t fifo_size;   /*!< Size of `rx_fifo_buf`.        */
} uart_rx_fifo_t;

#if LPUART1_RX_DMA
static uart_rx_fifo_t lpuart1_rx_fifo = {.buf_size = LPUART1_RX_DMA_BUF_SIZE,
                                         .fifo_size = LPUART1_RX_DMA_FIFO_SIZE};
#endif /* LPUART1_RX_DMA */

#if USART1_RX_DMA
static uart_rx_fifo_t usart1_rx_fifo = {.buf_size = USART1_RX_DMA_BUF_SIZE,
                                        .fifo_size = USART1_RX_DMA_FIFO_SIZE};
#endif /* USART1_RX_DMA */

#if USART2_RX_DMA
static uart_rx_fifo_t usart2_rx_fifo = {.buf_size = USART2_RX_DMA_BUF_SIZE,
                                        .fifo_size = USART2_RX_DMA_FIFO_SIZE};
#endif /* USART2_RX_DMA */

#if USART3_RX_DMA
static uart_rx_fifo_t usart3_rx_fifo = {.buf_size = USART3_RX_DMA_BUF_SIZE,
                                        .fifo_size = USART3_RX_DMA_FIFO_SIZE};
#endif /* USART3_RX_DMA */

#if UART4_RX_DMA
static uart_rx_fifo_t uart4_rx_fifo = {.buf_size = UART4_RX_DMA_BUF_SIZE,
                                       .fifo_size = UART4_RX_DMA_FIFO_SIZE};
#endif /* UART4_RX_DMA */

#if UART5_RX_DMA
static uart_rx_fifo_t uart5_rx_fifo = {.buf_size = UART5_RX_DMA_BUF_SIZE,
                                       .fifo_size = UART5_RX_DMA_FIFO_SIZE};
#endif /* UART5_RX_DMA */

/* The buf of `uart_scanf`. */
static char uart_ex_rx_buffer[UART_EX_FMT_BUF_SIZE];

/**
 * @}
 */

/*****************************************************************************
 * @defgroup Private functions of UART RX.
 * @{
 */

void uart_dmarx_idle_callback(UART_HandleTypeDef *huart);
void uart_dmarx_halfdone_callback(UART_HandleTypeDef *huart);
void uart_dmarx_done_callback(UART_HandleTypeDef *huart);

/**
 * @brief Identify the UART receive fifo by handle.
 *
 * @param huart The handle of UART
 * @return The point of UART rx fifo.
 */
static uart_rx_fifo_t *uart_rx_identify(UART_HandleTypeDef *huart) {
    switch ((uintptr_t)huart->Instance) {
#if LPUART1_RX_DMA
        case LPUART1_BASE: {
            return &lpuart1_rx_fifo;
        }
#endif /* LPUART1_RX_DMA */

#if USART1_RX_DMA
        case USART1_BASE: {
            return &usart1_rx_fifo;
        }
#endif /* USART1_RX_DMA */

#if USART2_RX_DMA
        case USART2_BASE: {
            return &usart2_rx_fifo;
        }
#endif /* USART2_RX_DMA */

#if USART3_RX_DMA
        case USART3_BASE: {
            return &usart3_rx_fifo;
        }
#endif /* USART3_RX_DMA */

#if UART4_RX_DMA
        case UART4_BASE: {
            return &uart4_rx_fifo;
        }
#endif /* UART4_RX_DMA */

#if UART5_RX_DMA
        case UART5_BASE: {
            return &uart5_rx_fifo;
        }
#endif /* UART5_RX_DMA */

        default: {
        } break;
    }

    return NULL;
}

/**
 * @}
 */

/*****************************************************************************
 * @defgroup Public UART RX functions.
 * @{
 */

/**
 * @brief Initialize the UART DMA Rx.
 *
 * @param huart The handle of UART.
 */
void uart_ex_rx_init(UART_HandleTypeDef *huart) {
    bool rx_init_flag = false;

    if (((huart->gState) & HAL_UART_STATE_READY) == 0) {
        /* The UART is not inited. */
        Error_Handler();
    }

    switch ((uint32_t)huart->Instance) {
        case (uint32_t)LPUART1: {
            rx_init_flag = LPUART1_RX_DMA;
        } break;
        case (uint32_t)USART1: {
            rx_init_flag = USART1_RX_DMA;
        } break;
        case (uint32_t)USART2: {
            rx_init_flag = USART2_RX_DMA;
        } break;
        case (uint32_t)USART3: {
            rx_init_flag = USART3_RX_DMA;
        } break;
        case (uint32_t)UART4: {
            rx_init_flag = UART4_RX_DMA;
        } break;
        case (uint32_t)UART5: {
            rx_init_flag = UART5_RX_DMA;
        } break;
        default:
            break;
    }

    if (rx_init_flag) {
        uart_rx_fifo_t *uart_rx_fifo = uart_rx_identify(huart);

        if (huart->hdmarx != NULL && uart_rx_fifo != NULL) {
            uart_rx_fifo->recv_buf = malloc(uart_rx_fifo->buf_size);
            uart_rx_fifo->rx_fifo_buf = malloc(uart_rx_fifo->fifo_size);
            uart_rx_fifo->rx_fifo =
                ring_fifo_init(uart_rx_fifo->rx_fifo_buf,
                               uart_rx_fifo->fifo_size, RF_TYPE_STREAM);

            // __HAL_UART_ENABLE_IT(huart, UART_IT_IDLE);       //没有用到IDLE中断如果不关闭会打断正常任务
            __HAL_UART_CLEAR_IDLEFLAG(huart);

            HAL_UART_Receive_DMA(huart, uart_rx_fifo->recv_buf,
                                 uart_rx_fifo->buf_size);
        } else {
            Error_Handler();
        }
    }
}

/**
 * @brief Deinitialize the UART DMA Rx.
 *
 * @param huart The handle of UART.
 */
void uart_ex_rx_deinit(UART_HandleTypeDef *huart) {
    if (((huart->gState) & HAL_UART_STATE_READY) == 0) {
        /* The UART is not inited. */
        Error_Handler();
    }

    if (huart->hdmarx != NULL) {
        uart_rx_fifo_t *uart_rx_fifo = uart_rx_identify(huart);
        if (uart_rx_fifo != NULL) {
            HAL_DMA_Abort(huart->hdmarx);
            free(uart_rx_fifo->recv_buf);
            free(uart_rx_fifo->rx_fifo_buf);
            ring_fifo_destroy(uart_rx_fifo->rx_fifo);
        }
    } else {
        Error_Handler();
    }
}

/**
 * @brief UART received idle callback.
 *
 * @param huart The handle of UART
 */
void uart_dmarx_idle_callback(UART_HandleTypeDef *huart) {
    uart_rx_fifo_t *uart_rx_fifo = uart_rx_identify(huart);
    if (uart_rx_fifo == NULL) {
        return;
    }

    if ((huart->hdmarx == NULL) || (huart->RxXferSize == 0U) ||
        (huart->pRxBuffPtr == NULL) || (uart_rx_fifo->rx_fifo == NULL)) {
        return;
    }

    uint32_t tail_ptr;
    uint32_t copy, offset;

    /**
     * +~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~+
     * |     head_ptr          tail_ptr         |
     * |         |                 |            |
     * |         v                 v            |
     * | --------*******************----------- |
     * +~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~+
     */

    /* Received */
    tail_ptr = huart->RxXferSize - __HAL_DMA_GET_COUNTER(huart->hdmarx);

    offset = (uart_rx_fifo->head_ptr) % (uint32_t)(huart->RxXferSize);

    /* 调试暂停后可能出现 tail 回退，防止无符号减法下溢导致 FIFO 污染 */
    if (tail_ptr < offset) {
        uart_rx_fifo->head_ptr = tail_ptr;
        return;
    }

    copy = tail_ptr - offset;
    uart_rx_fifo->head_ptr += copy;

    ring_fifo_write(uart_rx_fifo->rx_fifo, huart->pRxBuffPtr + offset, copy);
}

/**
 * @brief UART DMA half overflow callback.
 *
 * @param huart The handle of UART
 */
void uart_dmarx_halfdone_callback(UART_HandleTypeDef *huart) {
    uart_rx_fifo_t *uart_rx_fifo = uart_rx_identify(huart);
    if (uart_rx_fifo == NULL) {
        return;
    }

    uint32_t tail_ptr;
    uint32_t offset, copy;

    /**
     * +~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~+
     * |                  half                  |
     * |     head_ptr   tail_ptr                |
     * |         |          |                   |
     * |         v          v                   |
     * | --------*******************----------- |
     * +~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~+
     */

    tail_ptr = (huart->RxXferSize >> 1) + (huart->RxXferSize & 1);

    offset = (uart_rx_fifo->head_ptr) % (uint32_t)(huart->RxXferSize);
    copy = tail_ptr - offset;
    uart_rx_fifo->head_ptr += copy;

    ring_fifo_write(uart_rx_fifo->rx_fifo, huart->pRxBuffPtr + offset, copy);
}

/**
 * @brief UART DMA overflow callback.
 *
 * @param huart The handle of UART
 */
void uart_dmarx_done_callback(UART_HandleTypeDef *huart) {
    uart_rx_fifo_t *uart_rx_fifo = uart_rx_identify(huart);
    if (uart_rx_fifo == NULL) {
        return;
    }

    uint32_t tail_ptr;
    uint32_t offset, copy;

    /**
     * +~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~+
     * |                  half                  |
     * |                    | head_ptr tail_ptr |
     * |                    |    |            | |
     * |                    v    v            v |
     * | ------------------------************** |
     * +~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~+
     */

    tail_ptr = huart->RxXferSize;

    offset = (uart_rx_fifo->head_ptr) % (uint32_t)(huart->RxXferSize);
    copy = tail_ptr - offset;
    uart_rx_fifo->head_ptr += copy;

    ring_fifo_write(uart_rx_fifo->rx_fifo, huart->pRxBuffPtr + offset, copy);

    if (huart->hdmarx->Init.Mode != DMA_CIRCULAR) {
        /* Reopen the DMA receive. */
        while (HAL_UART_Receive_DMA(huart, huart->pRxBuffPtr,
                                    huart->RxXferSize) != HAL_OK) {
            __HAL_UNLOCK(huart);
        }
    }
}

/**
 * @brief Read from UART Receive fifo.
 *
 * @param huart The handle of UART
 * @param[out] buf The data buf which receive the data from the fifo.
 * @param buf_size The size of buf.
 * @return The length that be received.
 */
uint32_t uart_dmarx_read(UART_HandleTypeDef *huart, void *buf,
                         size_t buf_size) {
    if ((buf == NULL) || (buf_size == 0)) {
        return 0;
    }
    uart_rx_fifo_t *uart_rx_fifo = uart_rx_identify(huart);

    if (uart_rx_fifo == NULL) {
        return 0;
    }

    return ring_fifo_read(uart_rx_fifo->rx_fifo, buf, buf_size);
}

/**
 * @brief Resize the receive buf and fifo of UART.
 *
 * @param huart The handle of UART
 * @param buf_size New buf size
 * @param fifo_size New fifo size
 * @return Resize message:
 * @retval - 0: Success
 * @retval - 1: This uart not enable DMA Rx.
 * @retval - 2: This UART is enabled.
 * @retval - 3: Parameter Error, size can't be 0.
 * @warning Must be disabled the UART before resize!
 *          You should call `u(s)artx_deinit()` before call this function,
 *          than call `u(s)artx_init()` to using new size.
 *          It may allocated fail when reinitialize uart.
 */
uint8_t uart_dmarx_resize_fifo(UART_HandleTypeDef *huart, uint32_t buf_size,
                               uint32_t fifo_size) {
    if ((buf_size == 0) || (fifo_size == 0)) {
        return 3;
    }

    uart_rx_fifo_t *uart_rx_fifo = uart_rx_identify(huart);
    if (uart_rx_fifo == NULL) {
        return 1;
    }

    if (huart->hdmatx != NULL) {
        return 2;
    }

    uart_rx_fifo->buf_size = buf_size;
    uart_rx_fifo->fifo_size = fifo_size;
    return 0;
}

/**
 * @brief Get the buffer size of UART DMA Rx.
 *
 * @param huart The handle of UART.
 * @return The buffer size of UART.
 */
uint32_t uart_dmarx_get_buf_size(UART_HandleTypeDef *huart) {
    uart_rx_fifo_t *uart_rx_fifo = uart_rx_identify(huart);
    if (uart_rx_fifo == NULL) {
        return 0;
    }

    return uart_rx_fifo->buf_size;
}

/**
 * @brief Get the fifo size of UART DMA Rx.
 *
 * @param huart The handle of UART.
 * @return The buffer size of UART.
 */
uint32_t uart_dmarx_get_fifo_size(UART_HandleTypeDef *huart) {
    uart_rx_fifo_t *uart_rx_fifo = uart_rx_identify(huart);
    if (uart_rx_fifo == NULL) {
        return 0;
    }

    return uart_rx_fifo->fifo_size;
}

/**
 * @brief Formatted receive from the UART.
 *
 * @param huart The handle of UART.
 * @param __format The string with format.
 * @return The value of the macro EOF if an input failure occurs before any
 *         conversion. Otherwise, the scanf function returns the number of
 *         input items assigned, which can be fewer than provided for, or
 *         even zero, in the event of an early matching failure.
 */
int uart_scanf(UART_HandleTypeDef *huart, const char *__format, ...) {
    uint16_t str_len = 0;
    int res;
    va_list ap;

    if (((huart->gState) & HAL_UART_STATE_READY) == 0) {
        /* The UART is not inited. */
        return 0;
    }

    if (huart->hdmarx != NULL) {
        while (str_len == 0) {
            str_len = uart_dmarx_read(huart, uart_ex_rx_buffer,
                                      sizeof(uart_ex_rx_buffer));
        }
    } else {
        HAL_UARTEx_ReceiveToIdle(huart, (uint8_t *)uart_ex_rx_buffer,
                                 sizeof(uart_ex_rx_buffer), &str_len, 0xFFFF);
    }

    va_start(ap, __format);
    res = vsscanf((char *)uart_ex_rx_buffer, __format, ap);
    va_end(ap);

    return res;
}

/**
 * @}
 */

/*****************************************************************************
 * @defgroup UART RX interrupt callbacks.
 * @{
 */

/**
 * @brief UART error callbacks.
 *
 * @param huart The handle of UART.
 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
    __IO uint32_t error_code = 0x00U;
    uart_rx_fifo_t *uart_rx_fifo = uart_rx_identify(huart);

    error_code = HAL_UART_GetError(huart);
    if (HAL_UART_ERROR_NONE == error_code) {
        return;
    }

    if ((error_code & HAL_UART_ERROR_PE) != 0U) {
        __HAL_UART_CLEAR_PEFLAG(huart);
    }

    if ((error_code & HAL_UART_ERROR_NE) != 0U) {
        __HAL_UART_CLEAR_NEFLAG(huart);
    }

    if ((error_code & HAL_UART_ERROR_FE) != 0U) {
        __HAL_UART_CLEAR_FEFLAG(huart);
    }

    if ((error_code & HAL_UART_ERROR_ORE) != 0U) {
        __HAL_UART_CLEAR_OREFLAG(huart);
    }

    __HAL_UART_FLUSH_DRREGISTER(huart);

    if ((uart_rx_fifo != NULL) && (huart->hdmarx != NULL) &&
        (uart_rx_fifo->recv_buf != NULL) && (uart_rx_fifo->buf_size > 0U)) {
        HAL_UART_AbortReceive(huart);
        uart_rx_fifo->head_ptr = 0;
        if (uart_rx_fifo->rx_fifo != NULL) {
            uart_rx_fifo->rx_fifo->head = 0;
            uart_rx_fifo->rx_fifo->tail = 0;
        }

        HAL_StatusTypeDef start_status = HAL_ERROR;
        for (uint32_t retry = 0; retry < 3U; ++retry) {
            start_status = HAL_UART_Receive_DMA(huart, uart_rx_fifo->recv_buf,
                                                uart_rx_fifo->buf_size);
            if (start_status == HAL_OK) {
                break;
            }

            if (start_status == HAL_BUSY) {
                __HAL_UNLOCK(huart);
            } else {
                break;
            }
        }

        if (start_status != HAL_OK) {
            return;
        }

        /* HAL_UART_AbortReceive may clear IDLE interrupt, recover it here. */
        __HAL_UART_CLEAR_IDLEFLAG(huart);
        __HAL_UART_ENABLE_IT(huart, UART_IT_IDLE);
    }
}

#if USE_HAL_UART_REGISTER_CALLBACKS == 0

__weak void unitree_uart_rx_cplt_callback(UART_HandleTypeDef *huart) {
    (void)huart;
}

/**
 * @brief Rx Transfer completed callbacks.
 *
 * @param huart The handle of UART.
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->hdmarx != NULL) {
        uart_dmarx_done_callback(huart);
    }
    unitree_uart_rx_cplt_callback(huart);
}

/**
 * @brief Rx Half Transfer completed callbacks.
 *
 * @param huart The handle of UART.
 */
void HAL_UART_RxHalfCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->hdmarx != NULL) {
        uart_dmarx_halfdone_callback(huart);
    }
}

#endif /* USE_HAL_UART_REGISTER_CALLBACKS == 0 */

/**
 * @}
 */

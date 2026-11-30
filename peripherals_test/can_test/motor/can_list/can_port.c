/**
 * @file    can_port.c
 * @brief   CAN 底层适配层实现，基于 CubeMX 生成的 FDCAN 句柄
 */

#include "can_port.h"

#include <stddef.h>

#if CAN_LIST_USE_FDCAN

#define CAN_PORT_MAX_CAN 3U

/* FDCAN 中断优先级，数值必须 >= FreeRTOS 的 configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY */
#ifndef CAN_PORT_IRQ_PRIORITY
#define CAN_PORT_IRQ_PRIORITY 5U
#endif

static uint8_t s_started[CAN_PORT_MAX_CAN];

/*
 * CubeMX 的 NVIC 里如果没有勾选某一路 FDCAN 的中断，
 * 就用下面这几个兜底中断处理函数，保证 can_list 能收到反馈。
 * 如果 CubeMX 已经生成了对应函数，CMake 不会定义这些宏，避免重复定义。
 */
#ifdef CAN_PORT_PROVIDE_FDCAN1_IRQ
void FDCAN1_IT0_IRQHandler(void) {
    HAL_FDCAN_IRQHandler(&hfdcan1);
}

void FDCAN1_IT1_IRQHandler(void) {
    HAL_FDCAN_IRQHandler(&hfdcan1);
}
#endif /* CAN_PORT_PROVIDE_FDCAN1_IRQ */

#ifdef CAN_PORT_PROVIDE_FDCAN2_IRQ
void FDCAN2_IT0_IRQHandler(void) {
    HAL_FDCAN_IRQHandler(&hfdcan2);
}

void FDCAN2_IT1_IRQHandler(void) {
    HAL_FDCAN_IRQHandler(&hfdcan2);
}
#endif /* CAN_PORT_PROVIDE_FDCAN2_IRQ */

#ifdef CAN_PORT_PROVIDE_FDCAN3_IRQ
void FDCAN3_IT0_IRQHandler(void) {
    HAL_FDCAN_IRQHandler(&hfdcan3);
}

void FDCAN3_IT1_IRQHandler(void) {
    HAL_FDCAN_IRQHandler(&hfdcan3);
}
#endif /* CAN_PORT_PROVIDE_FDCAN3_IRQ */

static void can_enable_nvic(can_selected_t can_select) {
    switch (can_select) {
#if FDCAN1_ENABLE
        case can1_selected: {
            HAL_NVIC_SetPriority(FDCAN1_IT0_IRQn, CAN_PORT_IRQ_PRIORITY, 0U);
            HAL_NVIC_EnableIRQ(FDCAN1_IT0_IRQn);
            HAL_NVIC_SetPriority(FDCAN1_IT1_IRQn, CAN_PORT_IRQ_PRIORITY, 0U);
            HAL_NVIC_EnableIRQ(FDCAN1_IT1_IRQn);
        } break;
#endif /* FDCAN1_ENABLE */

#if FDCAN2_ENABLE
        case can2_selected: {
            HAL_NVIC_SetPriority(FDCAN2_IT0_IRQn, CAN_PORT_IRQ_PRIORITY, 0U);
            HAL_NVIC_EnableIRQ(FDCAN2_IT0_IRQn);
            HAL_NVIC_SetPriority(FDCAN2_IT1_IRQn, CAN_PORT_IRQ_PRIORITY, 0U);
            HAL_NVIC_EnableIRQ(FDCAN2_IT1_IRQn);
        } break;
#endif /* FDCAN2_ENABLE */

#if FDCAN3_ENABLE
        case can3_selected: {
            HAL_NVIC_SetPriority(FDCAN3_IT0_IRQn, CAN_PORT_IRQ_PRIORITY, 0U);
            HAL_NVIC_EnableIRQ(FDCAN3_IT0_IRQn);
            HAL_NVIC_SetPriority(FDCAN3_IT1_IRQn, CAN_PORT_IRQ_PRIORITY, 0U);
            HAL_NVIC_EnableIRQ(FDCAN3_IT1_IRQn);
        } break;
#endif /* FDCAN3_ENABLE */

        default: break;
    }
}

static uint32_t can_len_to_dlc(uint8_t len) {
    switch (len) {
        case 0: return FDCAN_DLC_BYTES_0;
        case 1: return FDCAN_DLC_BYTES_1;
        case 2: return FDCAN_DLC_BYTES_2;
        case 3: return FDCAN_DLC_BYTES_3;
        case 4: return FDCAN_DLC_BYTES_4;
        case 5: return FDCAN_DLC_BYTES_5;
        case 6: return FDCAN_DLC_BYTES_6;
        case 7: return FDCAN_DLC_BYTES_7;
        case 8: return FDCAN_DLC_BYTES_8;
        default: return FDCAN_DLC_BYTES_8;
    }
}

void *can_get_handle(can_selected_t can_select) {
    switch (can_select) {
#if FDCAN1_ENABLE
        case can1_selected: return (void *)&hfdcan1;
#endif /* FDCAN1_ENABLE */

#if FDCAN2_ENABLE
        case can2_selected: return (void *)&hfdcan2;
#endif /* FDCAN2_ENABLE */

#if FDCAN3_ENABLE
        case can3_selected: return (void *)&hfdcan3;
#endif /* FDCAN3_ENABLE */

        default: return NULL;
    }
}

uint8_t can_hal_init(can_selected_t can_select) {
    FDCAN_HandleTypeDef *hcan = (FDCAN_HandleTypeDef *)can_get_handle(can_select);

    if (hcan == NULL) {
        return 1;
    }

    if (s_started[can_select]) {
        return 0;
    }

    /* 不配置具体滤波器时，使用全局滤波器接收所有标准/扩展帧到 FIFO0 */
    if (HAL_FDCAN_ConfigGlobalFilter(hcan, FDCAN_ACCEPT_IN_RX_FIFO0,
                                     FDCAN_ACCEPT_IN_RX_FIFO0,
                                     FDCAN_REJECT_REMOTE,
                                     FDCAN_REJECT_REMOTE) != HAL_OK) {
        return 2;
    }

    if (HAL_FDCAN_Start(hcan) != HAL_OK) {
        return 3;
    }

    if (HAL_FDCAN_ActivateNotification(
            hcan, FDCAN_IT_RX_FIFO0_NEW_MESSAGE | FDCAN_IT_RX_FIFO1_NEW_MESSAGE,
            0U) != HAL_OK) {
        return 4;
    }

    /* CubeMX 没勾 NVIC 时也能正常接收 */
    can_enable_nvic(can_select);

    s_started[can_select] = 1U;

    return 0;
}

uint8_t can_hal_deinit(can_selected_t can_select) {
    FDCAN_HandleTypeDef *hcan = (FDCAN_HandleTypeDef *)can_get_handle(can_select);

    if (hcan == NULL) {
        return 1;
    }

    (void)HAL_FDCAN_DeactivateNotification(
        hcan, FDCAN_IT_RX_FIFO0_NEW_MESSAGE | FDCAN_IT_RX_FIFO1_NEW_MESSAGE);
    (void)HAL_FDCAN_Stop(hcan);

    s_started[can_select] = 0U;

    return 0;
}

uint8_t can_send_message(can_selected_t can_select, uint32_t id_type,
                         uint32_t id, uint8_t len, uint8_t *data) {
    FDCAN_HandleTypeDef *hcan = (FDCAN_HandleTypeDef *)can_get_handle(can_select);
    FDCAN_TxHeaderTypeDef tx_header;

    if (hcan == NULL || data == NULL) {
        return 1;
    }

    if (len > 8U) {
        len = 8U;
    }

    tx_header.Identifier = id;
    tx_header.IdType =
        (id_type == CAN_ID_EXT) ? FDCAN_EXTENDED_ID : FDCAN_STANDARD_ID;
    tx_header.TxFrameType = FDCAN_DATA_FRAME;
    tx_header.DataLength = can_len_to_dlc(len);
    tx_header.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    tx_header.BitRateSwitch = FDCAN_BRS_OFF;
    tx_header.FDFormat = FDCAN_CLASSIC_CAN;
    tx_header.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    tx_header.MessageMarker = 0U;

    if (HAL_FDCAN_AddMessageToTxFifoQ(hcan, &tx_header, data) != HAL_OK) {
        return 2;
    }

    return 0;
}

#else /* CAN_LIST_USE_FDCAN */

uint8_t can_hal_init(can_selected_t can_select) {
    (void)can_select;
    return 1;
}

uint8_t can_hal_deinit(can_selected_t can_select) {
    (void)can_select;
    return 1;
}

void *can_get_handle(can_selected_t can_select) {
    (void)can_select;
    return NULL;
}

uint8_t can_send_message(can_selected_t can_select, uint32_t id_type,
                         uint32_t id, uint8_t len, uint8_t *data) {
    (void)can_select;
    (void)id_type;
    (void)id;
    (void)len;
    (void)data;
    return 1;
}

#endif /* CAN_LIST_USE_FDCAN */

/**
 * @file    can_port.h
 * @brief   CAN 底层适配层
 *
 *          can_list 与各电机驱动来自通用 bsp，默认依赖一个名为 can.c 的
 *          底层实现。本工程直接使用 CubeMX 生成的 FDCAN 初始化，因此在这里
 *          提供最小适配：
 *            - can_selected_t 枚举
 *            - can_send_message()
 *            - can_hal_init() 配置全局滤波器并启动 FDCAN
 *
 *          CubeMX 里只需要正常配置 FDCAN 时钟、引脚、波特率即可，不需要在
 *          生成的 fdcan.c 里手工添加其它代码。
 */

#ifndef __CAN_PORT_H
#define __CAN_PORT_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include "main.h"

/* 默认使用 FDCAN，使用 bxCAN 的芯片可在 CMake 中改为 0 */
#ifndef CAN_LIST_USE_FDCAN
#define CAN_LIST_USE_FDCAN 1
#endif

#if CAN_LIST_USE_FDCAN
#include "fdcan.h"
#else
#include "can.h"
#endif

/* 当前工程实际存在的 FDCAN 实例，可在 CMake 中覆盖 */
#ifndef FDCAN1_ENABLE
#define FDCAN1_ENABLE 1
#endif

#ifndef FDCAN2_ENABLE
#define FDCAN2_ENABLE 1
#endif

#ifndef FDCAN3_ENABLE
#define FDCAN3_ENABLE 1
#endif

/**
 * @brief 选择使用哪一个 CAN 通信
 * @note  数值同时作为 can_list 内部表数组下标，必须从 0 开始连续。
 */
typedef enum {
    can1_selected = 0x00U,
    can2_selected = 0x01U,
    can3_selected = 0x02U
} can_selected_t;

/* 兼容 bxCAN 风格的 ID / 帧类型宏 */
#if CAN_LIST_USE_FDCAN
#ifndef CAN_ID_STD
#define CAN_ID_STD FDCAN_STANDARD_ID
#endif

#ifndef CAN_ID_EXT
#define CAN_ID_EXT FDCAN_EXTENDED_ID
#endif

#ifndef CAN_RTR_DATA
#define CAN_RTR_DATA FDCAN_DATA_FRAME
#endif

#ifndef CAN_RTR_REMOTE
#define CAN_RTR_REMOTE FDCAN_REMOTE_FRAME
#endif
#endif /* CAN_LIST_USE_FDCAN */

/**
 * @brief 获取 can_selected_t 对应的 HAL 句柄
 * @return 句柄指针，can_select 非法或对应外设未启用时返回 NULL
 */
void *can_get_handle(can_selected_t can_select);

/**
 * @brief 启动 CubeMX 已初始化好的 FDCAN
 *
 *        配置全局滤波器（标准/扩展帧全部接收）、启动外设并打开 RX FIFO0/1
 *        新消息中断。需要在 FreeRTOS 启动之后、can_list_add_can() 之后调用。
 *
 * @return 0 成功，其它值失败
 */
uint8_t can_hal_init(can_selected_t can_select);

/**
 * @brief 停止 FDCAN
 */
uint8_t can_hal_deinit(can_selected_t can_select);

/**
 * @brief 发送一帧经典 CAN 数据
 *
 * @param can_select 选择 CAN
 * @param id_type CAN_ID_STD 或 CAN_ID_EXT
 * @param id CAN 标识符
 * @param len 数据长度，经典 CAN 为 0~8
 * @param data 数据指针
 * @return 0 成功，其它值失败
 */
uint8_t can_send_message(can_selected_t can_select, uint32_t id_type,
                         uint32_t id, uint8_t len, uint8_t *data);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __CAN_PORT_H */

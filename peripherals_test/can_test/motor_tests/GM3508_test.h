/**
 * @file    GM3508_test.h
 * @brief   GM3508 电机测试程序
 */

#ifndef __GM3508_TEST_H
#define __GM3508_TEST_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include <stdbool.h>

#include "can_list/can_list.h"

/**
 * @brief 启动 GM3508 测试任务
 * @param can_select 使用哪一个 CAN，例如 can1_selected
 * @return true 成功
 */
bool gm3508_test_init(can_selected_t can_select);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __GM3508_TEST_H */

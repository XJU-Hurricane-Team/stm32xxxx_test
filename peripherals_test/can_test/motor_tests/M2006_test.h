/**
 * @file    M2006_test.h
 * @brief   M2006 电机测试程序
 */

#ifndef __M2006_TEST_H
#define __M2006_TEST_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include <stdbool.h>

#include "can_list/can_list.h"

/**
 * @brief 启动 M2006 测试任务
 * @param can_select 使用哪一个 CAN，例如 can1_selected
 * @return true 成功
 */
bool m2006_test_init(can_selected_t can_select);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __M2006_TEST_H */

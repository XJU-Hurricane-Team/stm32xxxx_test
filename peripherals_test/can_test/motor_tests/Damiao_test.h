/**
 * @file    Damiao_test.h
 * @brief   达妙电机测试程序
 */

#ifndef __DAMIAO_TEST_H
#define __DAMIAO_TEST_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include <stdbool.h>

#include "can_list/can_list.h"

/**
 * @brief 启动达妙电机测试任务
 * @param can_select 使用哪一个 CAN，例如 can1_selected
 * @return true 成功
 */
bool damiao_test_init(can_selected_t can_select);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __DAMIAO_TEST_H */

/**
 * @file    can_main_test.h
 * @brief   CAN / 电机测试入口
 */

#ifndef __CAN_MAIN_TEST_H
#define __CAN_MAIN_TEST_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include <stdbool.h>

/**
 * @brief 初始化 CAN 底层并按 CMake 开关启动各电机测试任务
 * @return true 成功
 */
bool can_test_init(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __CAN_MAIN_TEST_H */

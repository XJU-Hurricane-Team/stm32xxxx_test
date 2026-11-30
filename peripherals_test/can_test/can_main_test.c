/**
 * @file    can_main_test.c
 * @brief   CAN / 电机测试入口
 *
 *          CubeMX 负责 FDCAN 的时钟、引脚与波特率初始化，这里负责：
 *            1. 建立 can_list 接收表
 *            2. 配置全局滤波器并启动 FDCAN
 *            3. 按 CMake 开关启动各电机测试任务
 */

#include "can_main_test.h"

#include "can_list/can_list.h"
#include "can_port.h"
#include "logger.h"

#if defined(CAN_TEST_ENABLE_GM6020)
#include "GM6020_test.h"
#endif

#if defined(CAN_TEST_ENABLE_GM3508)
#include "GM3508_test.h"
#endif

#if defined(CAN_TEST_ENABLE_M2006)
#include "M2006_test.h"
#endif

#if defined(CAN_TEST_ENABLE_DAMIAO)
#include "Damiao_test.h"
#endif

#define LOG_TAG "CAN_TEST"

/* 默认使用 CAN1，可在 CMake 中定义 CAN_TEST_CAN 覆盖 */
#ifndef CAN_TEST_CAN
#define CAN_TEST_CAN can1_selected
#endif

/* can_list 哈希表长度，按实际 ID 数量调整 */
#define CAN_TEST_STD_TABLE_LEN 16U
#define CAN_TEST_EXT_TABLE_LEN 4U

static bool s_inited = false;

bool can_test_init(void)
{
    uint8_t ret;

    if (s_inited)
    {
        return true;
    }

    ret = can_list_add_can(CAN_TEST_CAN, CAN_TEST_STD_TABLE_LEN,
                           CAN_TEST_EXT_TABLE_LEN);
    if (ret != 0)
    {
        LOGT_E("can list add failed: %u", (unsigned)ret);
        return false;
    }

    ret = can_hal_init(CAN_TEST_CAN);
    if (ret != 0)
    {
        LOGT_E("can hal init failed: %u", (unsigned)ret);
        return false;
    }

    LOGT_I("can hardware initialized");

#if defined(CAN_TEST_ENABLE_GM6020)
    if (!gm6020_test_init(CAN_TEST_CAN))
    {
        LOGT_E("gm6020 test init failed");
    }
#endif

#if defined(CAN_TEST_ENABLE_GM3508)
    if (!gm3508_test_init(CAN_TEST_CAN))
    {
        LOGT_E("gm3508 test init failed");
    }
#endif

#if defined(CAN_TEST_ENABLE_M2006)
    if (!m2006_test_init(CAN_TEST_CAN))
    {
        LOGT_E("m2006 test init failed");
    }
#endif

#if defined(CAN_TEST_ENABLE_DAMIAO)
    if (!damiao_test_init(CAN_TEST_CAN))
    {
        LOGT_E("damiao test init failed");
    }
#endif

    s_inited = true;

    return true;
}

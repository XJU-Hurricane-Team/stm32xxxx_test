/**
 * @file main_test.c
 * @author wkn
 * @brief 测试主程序，随手加的测试代码可以写这里
 * @version 0.1
 * @date 2026-11-22
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include "main_test.h"

#include "FreeRTOS.h"
#include "task.h"
#include "logger.h"
#include "main.h"

#define LOG_TAG "MIAN_TEST"

#define TEST_TASK_STACK_WORDS 1024U
#define TEST_TASK_PRIO        4U

static TaskHandle_t s_test_task = NULL;
static void test_task(void *argument);

static void test_task(void *argument)
{
    (void)argument;

    LOGT_I("test_task started");
    LOGT_I("STM32G474 石");//标注板子型号

    for (;;)
    {
        LOGT_I("test_task running, tick = %lu",
               (unsigned long)xTaskGetTickCount());

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void test_init(void)
{
    if (s_test_task != NULL)
    {
        return;
    }

    if (!logger_port_init())
    {
        return;
    }

    logger_init();

    if (xTaskCreate(test_task, "test_task", TEST_TASK_STACK_WORDS, NULL,
                    TEST_TASK_PRIO, &s_test_task) != pdPASS)
    {
        return;
    }

    LOGT_I("logger ready");
}
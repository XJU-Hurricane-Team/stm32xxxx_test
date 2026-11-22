#include "main_test.h"

#include "FreeRTOS.h"
#include "task.h"
#include "logger.h"
#include "main.h"

#define LOG_TAG "TEST"

#define TEST_TASK_STACK_WORDS 1024U
#define TEST_TASK_PRIO        4U

static TaskHandle_t s_test_task = NULL;
static void test_task(void *argument);

static void test_task(void *argument)
{
    (void)argument;

    LOGT_I("test_task started");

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
/**
 * @file    GM3508_test.c
 * @brief   GM3508 电机测试程序
 *
 *          默认使用 CAN1、ID 1，以三角波电流缓慢正反转。
 *          修改下面的宏即可切换 CAN、ID、电流幅值等。
 */

#include "GM3508_test.h"

#include "FreeRTOS.h"
#include "task.h"

#include "DJI-Motor/dji_bldc_motor.h"
#include "logger.h"
#include "main.h"

#define LOG_TAG "GM3508_TEST"

/* 电机 ID，可改为 CAN_Motor2_ID ~ CAN_Motor8_ID */
#define GM3508_TEST_ID          CAN_Motor1_ID
/* 电流幅值，M3508 范围约 -16384 ~ 16384，先从较小的值开始 */
#define GM3508_TEST_CURRENT     1000
/* 控制周期与日志周期 */
#define GM3508_TEST_PERIOD_MS   10U
#define GM3508_TEST_LOG_MS      500U
/* 上电后先保持 0 电流的时间 */
#define GM3508_TEST_WARMUP_MS   2000U
/* 三角波周期 */
#define GM3508_TEST_WAVE_MS     4000U

#define GM3508_TEST_TASK_STACK  512U
#define GM3508_TEST_TASK_PRIO   3U

static dji_motor_handle_t s_motor;
static can_selected_t s_can = can1_selected;

static StackType_t s_task_stack[GM3508_TEST_TASK_STACK];
static StaticTask_t s_task_tcb;
static TaskHandle_t s_task_handle = NULL;

static bool s_inited = false;

static int16_t gm3508_wave(uint32_t now_ms)
{
    uint32_t t;
    uint32_t half = GM3508_TEST_WAVE_MS / 2U;

    if (now_ms < GM3508_TEST_WARMUP_MS)
    {
        return 0;
    }

    t = (now_ms - GM3508_TEST_WARMUP_MS) % GM3508_TEST_WAVE_MS;

    if (t < half)
    {
        return (int16_t)(-GM3508_TEST_CURRENT +
                         (2 * GM3508_TEST_CURRENT * (int32_t)t) /
                             (int32_t)half);
    }

    return (int16_t)(GM3508_TEST_CURRENT -
                     (2 * GM3508_TEST_CURRENT * (int32_t)(t - half)) /
                         (int32_t)half);
}

static void gm3508_test_task(void *argument)
{
    uint32_t last_log = 0U;
    uint16_t group;
    uint8_t index;

    (void)argument;

    if (s_motor.motor_id <= CAN_Motor4_ID)
    {
        group = DJI_MOTOR_GROUP1;
        index = (uint8_t)(s_motor.motor_id - CAN_Motor1_ID);
    }
    else
    {
        group = DJI_MOTOR_GROUP2;
        index = (uint8_t)(s_motor.motor_id - CAN_Motor5_ID);
    }

    if (index > 3U)
    {
        index = 0U;
    }

    LOGT_I("gm3508 test started, id=0x%03X, group=0x%03X, index=%u",
           (unsigned)s_motor.motor_id, (unsigned)group, (unsigned)index);

    for (;;)
    {
        uint32_t now = HAL_GetTick();
        int16_t current[4] = {0};

        current[index] = gm3508_wave(now);

        dji_motor_set_current(s_can, group, current[0], current[1], current[2],
                              current[3]);

        if ((now - last_log) >= GM3508_TEST_LOG_MS)
        {
            int32_t deg10 = (int32_t)(s_motor.rotor_degree * 10.0f);
            int32_t current100 = (int32_t)(s_motor.real_current * 100.0f);

            last_log = now;

            LOGT_I("id=0x%03X speed=%d rpm current=%ld.%02ld A angle=%ld.%ld deg",
                   (unsigned)s_motor.motor_id, s_motor.speed_rpm,
                   (long)(current100 / 100), (long)(current100 < 0
                                                        ? -current100 % 100
                                                        : current100 % 100),
                   (long)(deg10 / 10),
                   (long)(deg10 < 0 ? -deg10 % 10 : deg10 % 10));
        }

        vTaskDelay(pdMS_TO_TICKS(GM3508_TEST_PERIOD_MS));
    }
}

bool gm3508_test_init(can_selected_t can_select)
{
    if (s_inited)
    {
        return true;
    }

    s_can = can_select;

    if (dji_motor_init(&s_motor, DJI_M3508, GM3508_TEST_ID, can_select, 0) !=
        0)
    {
        LOGT_E("gm3508 init failed");
        return false;
    }

    s_inited = true;

    if (s_task_handle == NULL)
    {
        s_task_handle = xTaskCreateStatic(
            gm3508_test_task, "gm3508_test", GM3508_TEST_TASK_STACK, NULL,
            GM3508_TEST_TASK_PRIO, s_task_stack, &s_task_tcb);
        configASSERT(s_task_handle != NULL);
    }

    return s_task_handle != NULL;
}

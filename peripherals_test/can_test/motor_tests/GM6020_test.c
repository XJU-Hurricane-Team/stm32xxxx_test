/**
 * @file    GM6020_test.c
 * @brief   GM6020 电机测试程序
 *
 *          默认使用 CAN1、ID 1，以正弦（三角）电压缓慢正反转。
 *          修改下面的宏即可切换 CAN、ID、电压幅值等。
 */

#include "GM6020_test.h"

#include "FreeRTOS.h"
#include "task.h"

#include "DJI-Motor/dji_bldc_motor.h"
#include "logger.h"
#include "main.h"

#define LOG_TAG "GM6020_TEST"

/* 电机 ID，可改为 CAN_GM6020_ID2 ~ CAN_GM6020_ID7 */
#define GM6020_TEST_ID          CAN_GM6020_ID1
/* 电压幅值，范围约 -30000 ~ 30000，先从较小的值开始 */
#define GM6020_TEST_VOLTAGE     2000
/* 控制周期与日志周期 */
#define GM6020_TEST_PERIOD_MS   10U
#define GM6020_TEST_LOG_MS      500U
/* 上电后先保持 0 电压的时间 */
#define GM6020_TEST_WARMUP_MS   2000U
/* 三角波周期 */
#define GM6020_TEST_WAVE_MS     4000U

#define GM6020_TEST_TASK_STACK  512U
#define GM6020_TEST_TASK_PRIO   3U

static dji_motor_handle_t s_motor;
static can_selected_t s_can = can1_selected;

static StackType_t s_task_stack[GM6020_TEST_TASK_STACK];
static StaticTask_t s_task_tcb;
static TaskHandle_t s_task_handle = NULL;

static bool s_inited = false;

static int16_t gm6020_wave(uint32_t now_ms)
{
    uint32_t t;
    uint32_t half = GM6020_TEST_WAVE_MS / 2U;

    if (now_ms < GM6020_TEST_WARMUP_MS)
    {
        return 0;
    }

    t = (now_ms - GM6020_TEST_WARMUP_MS) % GM6020_TEST_WAVE_MS;

    if (t < half)
    {
        return (int16_t)(-GM6020_TEST_VOLTAGE +
                         (2 * GM6020_TEST_VOLTAGE * (int32_t)t) /
                             (int32_t)half);
    }

    return (int16_t)(GM6020_TEST_VOLTAGE -
                     (2 * GM6020_TEST_VOLTAGE * (int32_t)(t - half)) /
                         (int32_t)half);
}

static void gm6020_test_task(void *argument)
{
    uint32_t last_log = 0U;
    int16_t voltage[4] = {0};
    uint16_t group;
    uint8_t index;

    (void)argument;

    /* 根据电机 ID 选择控制组和组内序号 */
    if (s_motor.motor_id >= CAN_GM6020_ID1 &&
        s_motor.motor_id <= CAN_GM6020_ID4)
    {
        group = DJI_GM6020_VOLTAGE_GROUP1;
        index = (uint8_t)(s_motor.motor_id - CAN_GM6020_ID1);
    }
    else
    {
        group = DJI_GM6020_VOLTAGE_GROUP2;
        index = (uint8_t)(s_motor.motor_id - CAN_GM6020_ID5);
    }

    if (index > 3U)
    {
        index = 0U;
    }

    LOGT_I("gm6020 test started, id=0x%03X, group=0x%03X, index=%u",
           (unsigned)s_motor.motor_id, (unsigned)group, (unsigned)index);

    for (;;)
    {
        uint32_t now = HAL_GetTick();

        voltage[0] = 0;
        voltage[1] = 0;
        voltage[2] = 0;
        voltage[3] = 0;
        voltage[index] = gm6020_wave(now);

        dji_gm6020_voltage_control(s_can, group, voltage[0], voltage[1],
                                   voltage[2], voltage[3]);

        if ((now - last_log) >= GM6020_TEST_LOG_MS)
        {
            int32_t deg10 = (int32_t)(s_motor.rotor_degree * 10.0f);

            last_log = now;

            LOGT_I("id=0x%03X speed=%d rpm torque=%d angle=%ld.%ld deg temp=%u C",
                   (unsigned)s_motor.motor_id, s_motor.speed_rpm,
                   s_motor.torque_current, (long)(deg10 / 10),
                   (long)(deg10 < 0 ? -deg10 % 10 : deg10 % 10),
                   (unsigned)s_motor.temperature);
        }

        vTaskDelay(pdMS_TO_TICKS(GM6020_TEST_PERIOD_MS));
    }
}

bool gm6020_test_init(can_selected_t can_select)
{
    if (s_inited)
    {
        return true;
    }

    s_can = can_select;

    if (dji_motor_init(&s_motor, DJI_GM6020, GM6020_TEST_ID, can_select, 0) !=
        0)
    {
        LOGT_E("gm6020 init failed");
        return false;
    }

    s_inited = true;

    if (s_task_handle == NULL)
    {
        s_task_handle = xTaskCreateStatic(
            gm6020_test_task, "gm6020_test", GM6020_TEST_TASK_STACK, NULL,
            GM6020_TEST_TASK_PRIO, s_task_stack, &s_task_tcb);
        configASSERT(s_task_handle != NULL);
    }

    return s_task_handle != NULL;
}

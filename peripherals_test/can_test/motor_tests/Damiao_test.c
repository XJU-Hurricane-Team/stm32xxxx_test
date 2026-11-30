/**
 * @file    Damiao_test.c
 * @brief   达妙电机测试程序
 *
 *          默认使用 CAN1，Master ID = 0x00，Device ID = 0x01，
 *          以较小的扭矩幅值缓慢正反转。使用前请确认设备 ID 与电机一致。
 */

#include "Damiao_test.h"

#include "FreeRTOS.h"
#include "task.h"

#include "Damiao-Motor/damiao.h"
#include "logger.h"
#include "main.h"

#define LOG_TAG "DAMIAO_TEST"

/* 反馈主机 ID 与控制设备 ID，需要与电机内部配置一致 */
#define DAMIAO_TEST_MASTER_ID   0x00U
#define DAMIAO_TEST_DEVICE_ID   0x01U
/* 电机型号 */
#define DAMIAO_TEST_MODEL       DM_J4310
/* 扭矩幅值，与电机绝对扭矩范围相关，先从较小的值开始 */
#define DAMIAO_TEST_TORQUE      0.2f
/* 位置/速度/扭矩限制，必须与上位机设置一致 */
#define DAMIAO_TEST_POS_LIMIT   12.5f
#define DAMIAO_TEST_SPD_LIMIT   30.0f
#define DAMIAO_TEST_TORQ_LIMIT  10.0f
/* 控制周期与日志周期 */
#define DAMIAO_TEST_PERIOD_MS   10U
#define DAMIAO_TEST_LOG_MS      500U
/* 上电后先保持 0 扭矩的时间 */
#define DAMIAO_TEST_WARMUP_MS   2000U
/* 三角波周期 */
#define DAMIAO_TEST_WAVE_MS     4000U

#define DAMIAO_TEST_TASK_STACK  512U
#define DAMIAO_TEST_TASK_PRIO   3U

static dm_handle_t s_motor;
static can_selected_t s_can = can1_selected;

static StackType_t s_task_stack[DAMIAO_TEST_TASK_STACK];
static StaticTask_t s_task_tcb;
static TaskHandle_t s_task_handle = NULL;

static bool s_inited = false;

static float damiao_wave(uint32_t now_ms)
{
    uint32_t t;
    uint32_t half = DAMIAO_TEST_WAVE_MS / 2U;

    if (now_ms < DAMIAO_TEST_WARMUP_MS)
    {
        return 0.0f;
    }

    t = (now_ms - DAMIAO_TEST_WARMUP_MS) % DAMIAO_TEST_WAVE_MS;

    if (t < half)
    {
        return -DAMIAO_TEST_TORQUE +
               (2.0f * DAMIAO_TEST_TORQUE * (float)t) / (float)half;
    }

    return DAMIAO_TEST_TORQUE -
           (2.0f * DAMIAO_TEST_TORQUE * (float)(t - half)) / (float)half;
}

static void damiao_test_task(void *argument)
{
    uint32_t last_log = 0U;

    (void)argument;

    LOGT_I("damiao test started, master=0x%02X, device=0x%02X",
           DAMIAO_TEST_MASTER_ID, DAMIAO_TEST_DEVICE_ID);

    for (;;)
    {
        uint32_t now = HAL_GetTick();
        float torque = damiao_wave(now);

        dm_motor_heartbeat(&s_motor);
        dm_mit_ctrl(&s_motor, 0.0f, 0.0f, 0.0f, 0.0f, torque);

        if ((now - last_log) >= DAMIAO_TEST_LOG_MS)
        {
            int32_t pos1000 = (int32_t)(s_motor.position * 1000.0f);
            int32_t speed100 = (int32_t)(s_motor.speed * 100.0f);
            int32_t torque1000 = (int32_t)(s_motor.torque * 1000.0f);

            last_log = now;

            LOGT_I("pos=%ld.%03ld speed=%ld.%02ld torque=%ld.%03ld err=%u "
                   "mos=%dC coil=%dC",
                   (long)(pos1000 / 1000),
                   (long)(pos1000 < 0 ? -pos1000 % 1000 : pos1000 % 1000),
                   (long)(speed100 / 100),
                   (long)(speed100 < 0 ? -speed100 % 100 : speed100 % 100),
                   (long)(torque1000 / 1000),
                   (long)(torque1000 < 0 ? -torque1000 % 1000
                                         : torque1000 % 1000),
                   (unsigned)s_motor.error,
                   (int)s_motor.mos_temperature,
                   (int)s_motor.motor_temperature);
        }

        vTaskDelay(pdMS_TO_TICKS(DAMIAO_TEST_PERIOD_MS));
    }
}

bool damiao_test_init(can_selected_t can_select)
{
    if (s_inited)
    {
        return true;
    }

    s_can = can_select;

    if (dm_motor_init(&s_motor, DAMIAO_TEST_MASTER_ID, DAMIAO_TEST_DEVICE_ID,
                      DM_MODE_MIT, DAMIAO_TEST_MODEL, DAMIAO_TEST_POS_LIMIT,
                      DAMIAO_TEST_SPD_LIMIT, DAMIAO_TEST_TORQ_LIMIT,
                      can_select) != 0)
    {
        LOGT_E("damiao init failed");
        return false;
    }

    dm_motor_enable(&s_motor);

    s_inited = true;

    if (s_task_handle == NULL)
    {
        s_task_handle = xTaskCreateStatic(
            damiao_test_task, "damiao_test", DAMIAO_TEST_TASK_STACK, NULL,
            DAMIAO_TEST_TASK_PRIO, s_task_stack, &s_task_tcb);
        configASSERT(s_task_handle != NULL);
    }

    return s_task_handle != NULL;
}

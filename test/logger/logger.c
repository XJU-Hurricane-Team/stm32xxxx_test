#include "logger.h"

#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include <stdarg.h>
#include <stdio.h>

#define LOGGER_TASK_PRIO        2U
#define LOGGER_TASK_STACK_WORDS 512U

static QueueHandle_t s_log_queue = NULL;
static TaskHandle_t  s_logger_task = NULL;

/* 仅在初始化阶段写入，运行期只读；指针读写本身是原子的 */
static const LogBackend_t *volatile s_backend = NULL;
static volatile uint32_t s_dropped_count = 0U;

static LogBackend_t s_write_backend;

static StaticQueue_t s_queue_cb;
static LogRec_t      s_queue_storage[LOG_QUEUE_DEPTH];
static StackType_t   s_task_stack[LOGGER_TASK_STACK_WORDS];
static StaticTask_t  s_task_tcb;

static const char *level_tag(uint8_t lvl)
{
    switch (lvl)
    {
    case LOG_LVL_ERROR:
        return "[E]";
    case LOG_LVL_WARN:
        return "[W]";
    case LOG_LVL_INFO:
        return "[I]";
    case LOG_LVL_DEBUG:
        return "[D]";
    default:
        return "[?]";
    }
}

static void logger_task(void *arg)
{
    (void)arg;

    LogRec_t rec;
    char line[LOG_MSG_MAX_LEN + 64U];

    for (;;)
    {
        if (xQueueReceive(s_log_queue, &rec, portMAX_DELAY) != pdTRUE)
        {
            continue;
        }

        const LogBackend_t *be = s_backend;
        if (be == NULL || be->write == NULL)
        {
            continue;
        }

        int n;
        if (rec.tag != NULL)
        {
            n = snprintf(line, sizeof(line), "%lu %s %s : %s\r\n",
                         (unsigned long)rec.tick,
                         level_tag(rec.level),
                         rec.tag,
                         rec.msg);
        }
        else
        {
            n = snprintf(line, sizeof(line), "%lu %s %s\r\n",
                         (unsigned long)rec.tick,
                         level_tag(rec.level),
                         rec.msg);
        }
        if (n <= 0)
        {
            continue;
        }

        size_t len = (size_t)n;
        if (len >= sizeof(line))
        {
            len = sizeof(line) - 1U;
        }

        if (be->free != NULL && be->free(be->ctx) < len)
        {
            s_dropped_count++;
            continue;
        }

        size_t done = 0U;
        while (done < len)
        {
            size_t written = be->write(line + done, len - done, be->ctx);
            if (written == 0U || written > (len - done))
            {
                break;
            }
            done += written;
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void logger_init(void)
{
    if (s_log_queue != NULL)
    {
        return;
    }

    s_log_queue = xQueueCreateStatic(LOG_QUEUE_DEPTH,
                                     sizeof(LogRec_t),
                                     (uint8_t *)s_queue_storage,
                                     &s_queue_cb);
    configASSERT(s_log_queue != NULL);

    s_logger_task = xTaskCreateStatic(logger_task,
                                      "logger_task",
                                      LOGGER_TASK_STACK_WORDS,
                                      NULL,
                                      LOGGER_TASK_PRIO,
                                      s_task_stack,
                                      &s_task_tcb);
    configASSERT(s_logger_task != NULL);
}

bool logger_register_backend(const LogBackend_t *backend)
{
    if (backend == NULL || backend->write == NULL)
    {
        return false;
    }

    s_backend = backend;
    return true;
}

bool logger_register_write(log_write_fn write, void *ctx)
{
    if (write == NULL)
    {
        return false;
    }

    s_write_backend.write = write;
    s_write_backend.free  = NULL;
    s_write_backend.ctx   = ctx;

    return logger_register_backend(&s_write_backend);
}

bool logger_backend_is_ready(void)
{
    return s_backend != NULL;
}

static bool logger_vpost(LogLevel_t lvl, const char *tag,
                         const char *fmt, va_list ap)
{
    if (s_log_queue == NULL || fmt == NULL)
    {
        return false;
    }

    LogRec_t rec;
    rec.tick  = xTaskGetTickCount();
    rec.level = (uint8_t)lvl;
    rec.tag   = tag;

    vsnprintf(rec.msg, sizeof(rec.msg), fmt, ap);

    /* 0 超时：日志可以丢，业务实时性不能丢 */
    if (xQueueSend(s_log_queue, &rec, 0) != pdTRUE)
    {
        s_dropped_count++;
        return false;
    }

    return true;
}

bool logger_post_tag(LogLevel_t lvl, const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    bool ok = logger_vpost(lvl, tag, fmt, ap);
    va_end(ap);
    return ok;
}

bool logger_post(LogLevel_t lvl, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    bool ok = logger_vpost(lvl, NULL, fmt, ap);
    va_end(ap);
    return ok;
}

static bool logger_vpost_isr(LogLevel_t lvl, const char *tag,
                             const char *fmt, va_list ap)
{
    if (s_log_queue == NULL || fmt == NULL)
    {
        return false;
    }

    LogRec_t rec;
    rec.tick  = xTaskGetTickCountFromISR();
    rec.level = (uint8_t)lvl;
    rec.tag   = tag;

    vsnprintf(rec.msg, sizeof(rec.msg), fmt, ap);

    BaseType_t higher_prio_woken = pdFALSE;
    BaseType_t ret = xQueueSendFromISR(s_log_queue, &rec, &higher_prio_woken);

    if (higher_prio_woken == pdTRUE)
    {
        portYIELD_FROM_ISR(higher_prio_woken);
    }

    if (ret != pdTRUE)
    {
        s_dropped_count++;
        return false;
    }

    return true;
}

bool logger_post_tag_isr(LogLevel_t lvl, const char *tag, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    bool ok = logger_vpost_isr(lvl, tag, fmt, ap);
    va_end(ap);
    return ok;
}

bool logger_post_isr(LogLevel_t lvl, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    bool ok = logger_vpost_isr(lvl, NULL, fmt, ap);
    va_end(ap);
    return ok;
}

uint32_t logger_get_dropped_count(void)
{
    return s_dropped_count;
}

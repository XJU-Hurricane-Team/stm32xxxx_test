#ifndef LOGGER_H
#define LOGGER_H


#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef ENABLE_DEFAULT_PORT
#include "logger_port.h"
#endif // ENABLE_DEFAULT_PORT

/* 使用 LOGT_x 宏前需要定义 LOG_TAG，位置可以在 include 之前或之后，
 * 只要在首次使用 LOGT_x 之前即可：
 *     #include "logger.h"
 *     #define LOG_TAG "MAIN"
 * 若希望使用默认标签，可写：
 *     #define LOG_TAG LOG_DEFAULT_TAG
 * 不使用 LOGT_x 宏的文件无需定义 LOG_TAG。
 */
 
#define LOG_DEFAULT_TAG ""

typedef enum
{
    LOG_LVL_ERROR = 0,
    LOG_LVL_WARN,
    LOG_LVL_INFO,
    LOG_LVL_DEBUG,
} LogLevel_t;

/* 单条日志正文的最大长度（不含时间戳、级别和标签前缀） */
#define LOG_MSG_MAX_LEN     96U

/* 日志队列深度，队列满时入队端直接丢弃 */
#define LOG_QUEUE_DEPTH     16U

typedef struct
{
    uint32_t    tick;
    uint8_t     level;
    const char *tag; /* 仅保存指针，tag 必须是字面量或静态存储 */
    char        msg[LOG_MSG_MAX_LEN];
} LogRec_t;

/* 
 * @return 
 *      写入后端，返回实际接受的字节数。
 *      允许返回值小于 len，表示后端忙或缓冲区不足.
 * 
 * @param *ctx 
 *      ctx是write函数的发送参数 例如uart_write(...,ctx),
 *      ctx可以为串口句柄例如&huart5 
 */
typedef size_t (*log_write_fn)(const char *data, size_t len, void *ctx);

/* 可选，查询后端当前可接收的字节数。
 * 返回 0 表示暂不可写；返回 SIZE_MAX 表示不限。可为 NULL。 */
typedef size_t (*log_free_fn)(void *ctx);

typedef struct
{
    log_write_fn write; /* 必须非 NULL */
    log_free_fn  free;  /* 可为 NULL，视为永远可写 */
    void        *ctx;   /* 透传给回调，比如 UART 句柄 */
} LogBackend_t;

/**
 * @brief 创建日志队列和日志任务。
 *        需在调度器启动后、首次使用日志前调用。
 */
void logger_init(void);

/**
 * @brief 注册或切换日志后端。
 *        运行期只读，建议仅在初始化阶段调用。
 * @return false 表示参数非法。
 */
bool logger_register_backend(const LogBackend_t *backend);

/**
 * @brief 直接注册一个发送函数（free 回调视为 NULL）。
 *        再次调用即可切换到其它介质（UART / USB CDC / RTT ...）。
 *        运行期热切换时，建议为每种介质定义持久化的 LogBackend_t
 *        并调用 logger_register_backend()，避免复用同一结构体产生竞争。
 */
bool logger_register_write(log_write_fn write, void *ctx);

/**
 * @brief 查询是否已注册后端。
 */
bool logger_backend_is_ready(void);

/**
 * @brief 任务上下文中提交一条日志（0 超时，队列满即丢弃）。
 */
bool logger_post(LogLevel_t lvl, const char *fmt, ...);

/**
 * @brief 任务上下文中提交一条带标签的日志。
 *        tag 必须是字面量或静态存储，logger 只保存指针。
 */
bool logger_post_tag(LogLevel_t lvl, const char *tag, const char *fmt, ...);

/**
 * @brief 中断上下文中提交一条日志。
 *        ISR 内不要使用浮点格式化，格式化开销应尽量小。
 */
bool logger_post_isr(LogLevel_t lvl, const char *fmt, ...);

/**
 * @brief 中断上下文中提交一条带标签的日志。
 *        tag 必须是字面量或静态存储。
 */
bool logger_post_tag_isr(LogLevel_t lvl, const char *tag, const char *fmt, ...);

/**
 * @brief 因队列满或后端拥塞而被丢弃的日志条数。
 */
uint32_t logger_get_dropped_count(void);

/* 编译期可裁剪：只有 level <= LOG_COMPILE_LEVEL 的日志会被保留。
 * 由于比较两侧均为常量，优化构建中会被完全删除。 */
#ifndef LOG_COMPILE_LEVEL
#define LOG_COMPILE_LEVEL LOG_LVL_DEBUG
#endif

#define LOG_E(fmt, ...)                                                       \
    do {                                                                      \
        if (LOG_LVL_ERROR <= LOG_COMPILE_LEVEL) {                             \
            (void)logger_post(LOG_LVL_ERROR, fmt, ##__VA_ARGS__);             \
        }                                                                     \
    } while (0)

#define LOG_W(fmt, ...)                                                       \
    do {                                                                      \
        if (LOG_LVL_WARN <= LOG_COMPILE_LEVEL) {                              \
            (void)logger_post(LOG_LVL_WARN, fmt, ##__VA_ARGS__);              \
        }                                                                     \
    } while (0)

#define LOG_I(fmt, ...)                                                       \
    do {                                                                      \
        if (LOG_LVL_INFO <= LOG_COMPILE_LEVEL) {                              \
            (void)logger_post(LOG_LVL_INFO, fmt, ##__VA_ARGS__);              \
        }                                                                     \
    } while (0)

#define LOG_D(fmt, ...)                                                       \
    do {                                                                      \
        if (LOG_LVL_DEBUG <= LOG_COMPILE_LEVEL) {                             \
            (void)logger_post(LOG_LVL_DEBUG, fmt, ##__VA_ARGS__);             \
        }                                                                     \
    } while (0)

#define LOG_E_ISR(fmt, ...)                                                   \
    do {                                                                      \
        if (LOG_LVL_ERROR <= LOG_COMPILE_LEVEL) {                             \
            (void)logger_post_isr(LOG_LVL_ERROR, fmt, ##__VA_ARGS__);         \
        }                                                                     \
    } while (0)

#define LOG_W_ISR(fmt, ...)                                                   \
    do {                                                                      \
        if (LOG_LVL_WARN <= LOG_COMPILE_LEVEL) {                              \
            (void)logger_post_isr(LOG_LVL_WARN, fmt, ##__VA_ARGS__);          \
        }                                                                     \
    } while (0)

#define LOG_I_ISR(fmt, ...)                                                   \
    do {                                                                      \
        if (LOG_LVL_INFO <= LOG_COMPILE_LEVEL) {                              \
            (void)logger_post_isr(LOG_LVL_INFO, fmt, ##__VA_ARGS__);          \
        }                                                                     \
    } while (0)

#define LOG_D_ISR(fmt, ...)                                                   \
    do {                                                                      \
        if (LOG_LVL_DEBUG <= LOG_COMPILE_LEVEL) {                             \
            (void)logger_post_isr(LOG_LVL_DEBUG, fmt, ##__VA_ARGS__);         \
        }                                                                     \
    } while (0)

/* 带标签版本：自动使用当前文件的 LOG_TAG。 */
#define LOGT_E(fmt, ...)                                                      \
    do {                                                                      \
        if (LOG_LVL_ERROR <= LOG_COMPILE_LEVEL) {                             \
            (void)logger_post_tag(LOG_LVL_ERROR, LOG_TAG, fmt,                \
                                  ##__VA_ARGS__);                             \
        }                                                                     \
    } while (0)

#define LOGT_W(fmt, ...)                                                      \
    do {                                                                      \
        if (LOG_LVL_WARN <= LOG_COMPILE_LEVEL) {                              \
            (void)logger_post_tag(LOG_LVL_WARN, LOG_TAG, fmt,                 \
                                  ##__VA_ARGS__);                             \
        }                                                                     \
    } while (0)

#define LOGT_I(fmt, ...)                                                      \
    do {                                                                      \
        if (LOG_LVL_INFO <= LOG_COMPILE_LEVEL) {                              \
            (void)logger_post_tag(LOG_LVL_INFO, LOG_TAG, fmt,                 \
                                  ##__VA_ARGS__);                             \
        }                                                                     \
    } while (0)

#define LOGT_D(fmt, ...)                                                      \
    do {                                                                      \
        if (LOG_LVL_DEBUG <= LOG_COMPILE_LEVEL) {                             \
            (void)logger_post_tag(LOG_LVL_DEBUG, LOG_TAG, fmt,                \
                                  ##__VA_ARGS__);                             \
        }                                                                     \
    } while (0)

#define LOGT_E_ISR(fmt, ...)                                                  \
    do {                                                                      \
        if (LOG_LVL_ERROR <= LOG_COMPILE_LEVEL) {                             \
            (void)logger_post_tag_isr(LOG_LVL_ERROR, LOG_TAG, fmt,            \
                                      ##__VA_ARGS__);                         \
        }                                                                     \
    } while (0)

#define LOGT_W_ISR(fmt, ...)                                                  \
    do {                                                                      \
        if (LOG_LVL_WARN <= LOG_COMPILE_LEVEL) {                              \
            (void)logger_post_tag_isr(LOG_LVL_WARN, LOG_TAG, fmt,             \
                                      ##__VA_ARGS__);                         \
        }                                                                     \
    } while (0)

#define LOGT_I_ISR(fmt, ...)                                                  \
    do {                                                                      \
        if (LOG_LVL_INFO <= LOG_COMPILE_LEVEL) {                              \
            (void)logger_post_tag_isr(LOG_LVL_INFO, LOG_TAG, fmt,             \
                                      ##__VA_ARGS__);                         \
        }                                                                     \
    } while (0)

#define LOGT_D_ISR(fmt, ...)                                                  \
    do {                                                                      \
        if (LOG_LVL_DEBUG <= LOG_COMPILE_LEVEL) {                             \
            (void)logger_post_tag_isr(LOG_LVL_DEBUG, LOG_TAG, fmt,            \
                                      ##__VA_ARGS__);                         \
        }                                                                     \
    } while (0)

#endif /* LOGGER_H */

#ifndef LOGGER_PORT_H
#define LOGGER_PORT_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// logger需要实现这两个函数进行发送，当然你也可以手动初始化，再手动注册



/**
 * @brief 日志后端初始化
 * 
 * @return true 
 * @return false 
 */
bool logger_port_init(void);


/**
 * @brief 日志后端需要提供一个这样的发送函数
 * 
 * @param data 
 * @param len 
 * @param ctx 
 * @return size_t 
 */
size_t logger_write(const char *data, size_t len, void *ctx);


#endif /* LOGGER_PORT_H */

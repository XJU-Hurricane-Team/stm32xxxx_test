/**
 * @file rs485.h
 * @author wkn
 * @brief rs485测试程序
 * @version 0.1
 * @date 2026-11-22
 * 
 * @copyright Copyright (c) 2026
 * 
 */


#ifndef RS485_H
#define RS485_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

bool rs485_test_init(void);

size_t rs485_write(const void *data, size_t len);

size_t rs485_read(void *buf, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* RS485_H */

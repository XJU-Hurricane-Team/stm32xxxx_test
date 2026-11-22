/**
 * @file i2c.h
 * @author wkn
 * @brief i2c测试程序（总线扫描）
 * @version 0.1
 * @date 2026-11-22
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef I2C_H
#define I2C_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

bool i2c_test_init(void);

bool i2c_probe(uint8_t addr7);

bool i2c_read_reg(uint8_t addr7, uint8_t reg, uint8_t *buf, size_t len);

bool i2c_write_reg(uint8_t addr7, uint8_t reg, const void *buf, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* I2C_H */

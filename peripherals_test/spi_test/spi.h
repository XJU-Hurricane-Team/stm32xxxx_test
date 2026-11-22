/**
 * @file spi.h
 * @author wkn
 * @brief spi测试程序
 * @version 0.1
 * @date 2026-11-22
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef SPI_H
#define SPI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

bool spi_test_init(void);

size_t spi_transfer(const void *tx, void *rx, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* SPI_H */

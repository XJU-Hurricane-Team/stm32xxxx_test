/**
 * @file adc.h
 * @author wkn
 * @brief adc测试程序（内部基准/温度传感器）
 * @version 0.1
 * @date 2026-11-22
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef ADC_H
#define ADC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

bool adc_test_init(void);

bool adc_read_channel(uint32_t channel, uint16_t *value);

#ifdef __cplusplus
}
#endif

#endif /* ADC_H */

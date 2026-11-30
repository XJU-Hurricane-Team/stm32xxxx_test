#include "peripherals_test.h"

#include "logger.h"

#define LOG_TAG "PERIPH_TEST"

#ifdef PERIPHERALS_ENABLE_RS485
#include "rs485.h"
#endif

#ifdef PERIPHERALS_ENABLE_MISC
#include "led.h"
#endif

#ifdef PERIPHERALS_ENABLE_SPI
#include "spi.h"
#endif

#ifdef PERIPHERALS_ENABLE_I2C
#include "i2c.h"
#endif

#ifdef PERIPHERALS_ENABLE_ADC
#include "adc.h"
#endif

#ifdef PERIPHERALS_ENABLE_CAN
#include "can_main_test.h"
#endif

void peripherals_test_init(void)
{
#ifdef PERIPHERALS_ENABLE_RS485
    (void)rs485_test_init();
    LOGT_I("rs485 test enabled");
#endif

#ifdef PERIPHERALS_ENABLE_MISC
    led_init();
    LOGT_I("misc test enabled");
#endif

#ifdef PERIPHERALS_ENABLE_SPI
    (void)spi_test_init();
    LOGT_I("spi test enabled");
#endif

#ifdef PERIPHERALS_ENABLE_I2C
    (void)i2c_test_init();
    LOGT_I("i2c test enabled");
#endif

#ifdef PERIPHERALS_ENABLE_ADC
    (void)adc_test_init();
    LOGT_I("adc test enabled");
#endif

#ifdef PERIPHERALS_ENABLE_CAN
    (void)can_test_init();
    LOGT_I("can test enabled");
#endif
}

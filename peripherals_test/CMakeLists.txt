#
#   外设测试程序集合，可以通过选项开关要测试的外设
#
option(ENABLE_RS485_TEST 生成rs485测试程序 ON)
option(ENABLE_MISC_TEST 生成杂项测试程序（比如led，key等等） ON)
option(ENABLE_SPI_TEST 生成spi测试程序 ON)
option(ENABLE_I2C_TEST 生成i2c测试程序 ON)
option(ENABLE_ADC_TEST 生成adc测试程序 ON)


set(LIB_NAME peripherals_test)

add_library(${LIB_NAME} STATIC
    peripherals_test.c
)

target_include_directories(${LIB_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(${LIB_NAME}
    PRIVATE
    stm32cubemx
    FreeRTOS
    logger
)


if(ENABLE_RS485_TEST)
add_subdirectory(rs485_test)
target_link_libraries(${LIB_NAME} PRIVATE rs485_test)
target_compile_definitions(${LIB_NAME} PRIVATE PERIPHERALS_ENABLE_RS485)
endif()

if(ENABLE_MISC_TEST)
add_subdirectory(Misc)
target_link_libraries(${LIB_NAME} PRIVATE Misc_test)
target_compile_definitions(${LIB_NAME} PRIVATE PERIPHERALS_ENABLE_MISC)
endif()

if(ENABLE_SPI_TEST)
add_subdirectory(spi_test)
target_link_libraries(${LIB_NAME} PRIVATE spi_test)
target_compile_definitions(${LIB_NAME} PRIVATE PERIPHERALS_ENABLE_SPI)
endif()

if(ENABLE_I2C_TEST)
add_subdirectory(i2c_test)
target_link_libraries(${LIB_NAME} PRIVATE i2c_test)
target_compile_definitions(${LIB_NAME} PRIVATE PERIPHERALS_ENABLE_I2C)
endif()

if(ENABLE_ADC_TEST)
add_subdirectory(adc_test)
target_link_libraries(${LIB_NAME} PRIVATE adc_test)
target_compile_definitions(${LIB_NAME} PRIVATE PERIPHERALS_ENABLE_ADC)
endif()

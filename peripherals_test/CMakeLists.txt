#
#   外设测试程序集合，可以通过选项开关要测试的外设
#
option(ENABLE_RS485_TEST 使用rs485测试程序 OFF)
option(ENABLE_MISC_TEST 使用杂项测试程序（比如led，key等等） OFF)
option(ENABLE_SPI_TEST 使用spi测试程序 OFF)
option(ENABLE_I2C_TEST 使用i2c测试程序 OFF)
option(ENABLE_ADC_TEST 使用adc测试程序 OFF)
option(ENABLE_CAN_TEST 使用can测试程序 OFF)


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

if(ENABLE_CAN_TEST)
add_subdirectory(can_test)
target_link_libraries(${LIB_NAME} PRIVATE can_test)
target_compile_definitions(${LIB_NAME} PRIVATE PERIPHERALS_ENABLE_CAN)
endif()

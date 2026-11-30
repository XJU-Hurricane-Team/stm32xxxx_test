#
#   常用电机驱动库
#   DJI_driver
#   Damiao_driver
#
set(LIB_NAME motor_lib)

option(ENABLE_FDCAN "是否启用 FDCAN" ON)

add_subdirectory(can_list)

add_library(${LIB_NAME}
    STATIC
    ./DJI-Motor/dji_bldc_motor.c
    ./Damiao-Motor/damiao.c
)

if(ENABLE_FDCAN)
    target_compile_definitions(${LIB_NAME} PUBLIC ENABLE_FDCAN=1)
else()
    target_compile_definitions(${LIB_NAME} PUBLIC ENABLE_FDCAN=0)
endif()

target_link_libraries(${LIB_NAME}
    PUBLIC
    stm32cubemx
    FreeRTOS
    can_lib
    USART_EX
)

target_include_directories(${LIB_NAME}
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
    PRIVATE
    ${CMAKE_SOURCE_DIR}/test_core/usart_ex
)

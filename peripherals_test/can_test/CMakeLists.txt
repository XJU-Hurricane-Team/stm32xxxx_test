#
#   CAN / 电机测试程序
#
#   在 CubeMX 中启用 FDCAN 后，打开 ENABLE_CAN_TEST，再按需打开要测试的电机。
#   注意：M3508 与 M2006 共用反馈 ID，不要在同一路 CAN 上同时启用。
#

option(ENABLE_GM6020_TEST "使用 GM6020 测试程序" ON)
option(ENABLE_GM3508_TEST "使用 GM3508 测试程序" OFF)
option(ENABLE_M2006_TEST "使用 M2006 测试程序" OFF)
option(ENABLE_DAMIAO_TEST "使用达妙电机测试程序" OFF)

# 测试使用的 FDCAN 编号：1 / 2 / 3（也可用 -DCAN_TEST_CAN_NUM=2 覆盖）
if(NOT DEFINED CAN_TEST_CAN_NUM)
    set(CAN_TEST_CAN_NUM "1")
endif()

set(LIB_NAME can_test)

add_subdirectory(motor)

add_library(${LIB_NAME} STATIC
    can_main_test.c
    motor_tests/GM6020_test.c
    motor_tests/GM3508_test.c
    motor_tests/M2006_test.c
    motor_tests/Damiao_test.c
)

target_include_directories(${LIB_NAME}
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/motor_tests
)

target_link_libraries(${LIB_NAME}
    PRIVATE
    stm32cubemx
    FreeRTOS
    logger
    PUBLIC
    motor_lib
)

if(CAN_TEST_CAN_NUM STREQUAL "1")
    target_compile_definitions(${LIB_NAME} PRIVATE CAN_TEST_CAN=can1_selected)
    message(STATUS "CAN test uses FDCAN1")
elseif(CAN_TEST_CAN_NUM STREQUAL "2")
    target_compile_definitions(${LIB_NAME} PRIVATE CAN_TEST_CAN=can2_selected)
    message(STATUS "CAN test uses FDCAN2")
elseif(CAN_TEST_CAN_NUM STREQUAL "3")
    target_compile_definitions(${LIB_NAME} PRIVATE CAN_TEST_CAN=can3_selected)
    message(STATUS "CAN test uses FDCAN3")
else()
    message(FATAL_ERROR "CAN_TEST_CAN_NUM must be 1, 2 or 3")
endif()

if(ENABLE_GM6020_TEST)
    target_compile_definitions(${LIB_NAME} PRIVATE CAN_TEST_ENABLE_GM6020)
endif()

if(ENABLE_GM3508_TEST)
    target_compile_definitions(${LIB_NAME} PRIVATE CAN_TEST_ENABLE_GM3508)
endif()

if(ENABLE_M2006_TEST)
    target_compile_definitions(${LIB_NAME} PRIVATE CAN_TEST_ENABLE_M2006)
endif()

if(ENABLE_DAMIAO_TEST)
    target_compile_definitions(${LIB_NAME} PRIVATE CAN_TEST_ENABLE_DAMIAO)
endif()

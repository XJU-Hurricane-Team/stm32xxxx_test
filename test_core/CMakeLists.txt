#
# 测试程序的核心用于输出日志等等
#

add_subdirectory(usart_ex)
add_subdirectory(logger)

set(LIB_NAME test_core)

add_library(${LIB_NAME} STATIC
main_test.c
)

target_include_directories(${LIB_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(${LIB_NAME} 
PRIVATE
stm32cubemx
FreeRTOS

USART_EX
logger
peripherals_test
)
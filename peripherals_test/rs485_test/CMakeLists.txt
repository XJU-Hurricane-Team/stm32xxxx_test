set(LIB_NAME rs485_test)

add_library(${LIB_NAME} STATIC
rs485.c
)

target_include_directories(${LIB_NAME} PUBLIC ./)

target_link_libraries(${LIB_NAME}
PRIVATE
stm32cubemx
FreeRTOS
USART_EX
logger
)

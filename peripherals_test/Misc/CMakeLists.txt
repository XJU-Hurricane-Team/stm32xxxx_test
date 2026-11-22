# 杂项模块 包括了led key 等等

set(LIB_NAME Misc_test)

add_library(${LIB_NAME} STATIC
    ./KEY/key.c
    ./LED/led.c
)

target_include_directories(${LIB_NAME}
    PUBLIC
    KEY
    LED
)

target_link_libraries(${LIB_NAME}
    PRIVATE
    stm32cubemx
    FreeRTOS
    
    USART_EX
    logger
)

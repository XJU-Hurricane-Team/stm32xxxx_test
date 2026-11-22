add_library(logger_port OBJECT ./logger_port.c)
target_include_directories(logger_port
    PUBLIC ./ 
    PRIVATE ../Inc
)

target_link_libraries(logger_port
    PRIVATE
    stm32cubemx
    FreeRTOS
    
    #使用串口后端发送
    USART_EX
)

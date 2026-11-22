#
#   一个简单log库
#
#   wkn
#
#   修改日志库后端只需要重做port层即可
#   通过编译选项可以切换后端（不过现在只有串口）
#

option(enable_float_output "是否启用浮点输出" ON)
option(enable_default_port "是否使用默认的输出" ON)

add_subdirectory(port)

set(LIB_NAME logger)

add_library(${LIB_NAME}
    STATIC
    logger.c
)

target_include_directories(${LIB_NAME}
    PUBLIC
    Inc
    PRIVATE
    port
)


if(enable_float_output)
# newlib-nano 默认不启用 printf 浮点格式化。
# logger 是静态库，本身没有链接步骤，必须用 INTERFACE 把选项传给最终可执行文件。
target_link_options(${LIB_NAME} INTERFACE -Wl,-u,_printf_float)
endif()

target_link_libraries(${LIB_NAME}
    PRIVATE
    stm32cubemx
    FreeRTOS
)

if(enable_default_port)
target_link_libraries(${LIB_NAME}
    PUBLIC
    logger_port
)

target_compile_definitions(${LIB_NAME} PUBLIC ENABLE_DEFAULT_PORT=1)
message(use default logger_port)
endif()
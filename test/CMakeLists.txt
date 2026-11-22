#这里要按依赖顺序排布 例如logger依赖usart_ex要放它前面
add_subdirectory(usart_ex)
add_subdirectory(logger)
add_subdirectory(Misc)

set(LIB_NAME main_test)

add_library(${LIB_NAME} STATIC
main_test.c
)

target_include_directories(${LIB_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(${LIB_NAME} 
PRIVATE
stm32cubemx
FreeRTOS

Misc
USART_EX
logger
)

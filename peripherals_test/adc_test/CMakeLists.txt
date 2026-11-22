set(LIB_NAME adc_test)

add_library(${LIB_NAME} STATIC
adc.c
)

target_include_directories(${LIB_NAME} PUBLIC ./)

target_link_libraries(${LIB_NAME}
PRIVATE
stm32cubemx
FreeRTOS
logger
)

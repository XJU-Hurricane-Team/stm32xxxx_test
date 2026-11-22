set(LIB_NAME i2c_test)

add_library(${LIB_NAME} STATIC
i2c.c
)

target_include_directories(${LIB_NAME} PUBLIC ./)

target_link_libraries(${LIB_NAME}
PRIVATE
stm32cubemx
FreeRTOS
logger
)

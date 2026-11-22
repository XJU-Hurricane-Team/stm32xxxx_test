set(LIB_NAME USART_EX)

add_library(${LIB_NAME}
STATIC
./ring_fifo/ring_fifo.c
./buffer_append/buffer_append.c

./usart_ex_init.c
./usart_rx.c
./usart_tx.c
)

target_link_libraries(${LIB_NAME}
PRIVATE
stm32cubemx
FreeRTOS
)

target_include_directories(${LIB_NAME}
PRIVATE
${CMAKE_CURRENT_SOURCE_DIR}/
${CMAKE_CURRENT_SOURCE_DIR}/buffer_append
${CMAKE_CURRENT_SOURCE_DIR}/ring_fifo
PUBLIC
./Inc
)

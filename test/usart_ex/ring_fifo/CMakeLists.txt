set(LIB_NAME ring_fifo)

add_library(${LIB_NAME}
STATIC
./ring_fifo.c
)

target_include_directories(${LIB_NAME}
PUBLIC
${CMAKE_CURRENT_SOURCE_DIR}
)

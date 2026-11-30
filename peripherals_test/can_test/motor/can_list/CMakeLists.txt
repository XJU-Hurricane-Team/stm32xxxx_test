# can

set(LIB_NAME can_lib)

option(CAN_LIST_USE_FDCAN "是否使用 FDCAN" ON)

add_library(${LIB_NAME} STATIC
    can_list.c
    can_port.c
)

# 如果 CubeMX 没有为某一路 FDCAN 生成中断处理函数，就在 can_port.c 里兜底，
# 避免因为 NVIC 没勾选导致只能发、不能收。
set(CAN_PORT_IT_SRC "${CMAKE_SOURCE_DIR}/Core/Src/stm32g4xx_it.c")
if(EXISTS "${CAN_PORT_IT_SRC}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
                 "${CAN_PORT_IT_SRC}")
    file(READ "${CAN_PORT_IT_SRC}" CAN_PORT_IT_CONTENT)
    foreach(_can_n 1 2 3)
        if(NOT CAN_PORT_IT_CONTENT MATCHES "FDCAN${_can_n}_IT0_IRQHandler")
            target_compile_definitions(${LIB_NAME} PRIVATE
                CAN_PORT_PROVIDE_FDCAN${_can_n}_IRQ=1)
            message(STATUS "can_port: provide FDCAN${_can_n} IRQ handlers")
        endif()
    endforeach()
endif()

if(CAN_LIST_USE_FDCAN)
    target_compile_definitions(${LIB_NAME} PUBLIC CAN_LIST_USE_FDCAN=1)
else()
    target_compile_definitions(${LIB_NAME} PUBLIC CAN_LIST_USE_FDCAN=0)
endif()

target_link_libraries(${LIB_NAME}
    PUBLIC
    stm32cubemx
    FreeRTOS
)

target_include_directories(${LIB_NAME}
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
)

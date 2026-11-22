#
#   外设测试程序集合，可以通过选项开关要测试的外设
#

set(LIB_NAME peripherals_test)
add_library(${LIB_NAME} INTERFACE)


option(ENABLE_RS485_TEST 生成rs485测试程序 ON)
option(ENABLE_MISC_TEST 生成杂项测试程序（比如led，key等等） ON)



if(ENABLE_RS485_TEST)
add_subdirectory(rs485_test)
target_link_libraries(${LIB_NAME} INTERFACE rs485_test)
endif()

if(ENABLE_MISC_TEST)
add_subdirectory(Misc)
target_link_libraries(${LIB_NAME} INTERFACE Misc)
endif()
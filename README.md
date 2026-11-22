# STM32G474外设测试程序

## 设计规范
- 通过cubemx修改硬件相关
    - 添加多个板子的 test.ioc设置                           --待实现--
- 尽量不修改cubemx库，多时候注册回调
- test_core 为测试程序的核心，包含初始化，日志输出等基础功能，
    - 需要确保串口可用（如果没有，修改logger/port层到你喜欢的输出）
- peripheral_test 里包含要测试的外设
- 外设按包分发，可以快捷的替换
    - 每个外设包例如usart_ex,驱动应该是自包含的，尽量不要引入除cubemx和freertos以外的外部依赖，如果需要多个外设配合工作，建议在外层编写程序引用
    - 包含自动测试程序                                      --待实现--
    - 包含一个标准的 void xxx_test(void)函数                --待实现--

## 使用方法
1. 在peripheral_test/CMakeLists.txt 里修改option选项即可改变编译内容,选择要使用的外设驱动
2. 向main_test.c里写测试程序即可
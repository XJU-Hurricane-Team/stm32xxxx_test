# 电机驱动库
    
* 因为不同的电机常常一起使用，而且电机数量不多，所以我将所有电机驱动放在一起
* 本项目中只有电机使用到了can，所以将can_list放到motor_lib中。

## 依赖：
1. stm32cubemx（需要启用can）
2. FreeRTOS

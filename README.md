# STM32G474外设测试程序
> 一个简单全面的测试程序，通过cmake开关和cubemx灵活选择需要测试的硬件
> 这个工程主要是为了方便AI和非电控组成员快速测试使用

## 设计规范
- 通过cubemx修改硬件相关
    - 添加多个板子的 test.ioc设置(通过git branch实现)               （待实现）
- 尽量不修改cubemx库，多使用注册回调
- test_core 为测试程序的核心，包含初始化，日志输出等基础功能，
    - 需要确保串口可用（如果没有，修改logger/port层到你喜欢的输出）
、- peripheral_test 里包含要测试的外设
- 外设按包分发，可以快捷的替换
    - 包内可以有多种测试程序，比如spi发送测试的同时加入回环测试接收
      测试等，通过cmake修改编译内容                                 （待实现）
    - 每个外设包例如usart_ex,驱动应该是自包含的，尽量不要引入除cub
      emx和freertos以外的外部依赖，如果需要多个外设配合工作，建议在
      外层编写程序引用
    - 包含一个test_init,通过宏开启对应的测试任务
    - 包含自动测试程序                                              （待实现） 


**todo**:
- [] 添加更多板子的支持
- [] 图形化的开关和设置界面
- [] EIDE转换工具
- [] 解决对串口的强依赖
- [] 打包工具链进工程，方便没有安装过stm32开发环境的人进行测试
- [] 所有外设留出可以用串口操作的API，方便AI操作

### 测试程序
...
### 测试驱动包设计规范
...



## 使用方法
1. 在peripheral_test/CMakeLists.txt 里修改option选项即可改变编译内容,选择要使用的外设驱动
2. 直接烧录可以使用默认的测试程序
3. 如果还要额外功能向peripheral_test.c里写测试程序即可(记得用git或求助AI)

### 修改 CMake 开关后注意缓存

`option()` 的值会保存在 `build/<Preset>/CMakeCache.txt` 里。只在
`CMakeLists.txt` 里把默认值改成 ON/OFF **不会覆盖已有的缓存**，所以经常
出现“明明关了，程序里还在跑”的情况。改完开关后按下面任一种方式更新缓存：

```powershell
# 1. 直接指定要改的选项（最常用）
cmake -S . -B build/Debug -DENABLE_SPI_TEST=ON -DENABLE_I2C_TEST=OFF
cmake --build build/Debug

# 2. 让 CMakeLists.txt 里的默认值重新生效
cmake -S . -B build/Debug -U "ENABLE_*_TEST"

# 3. 彻底重新生成配置（CMake 3.24+）
cmake --fresh -S . -B build/Debug
```

VSCode 里也可以按 `Ctrl+Shift+P` 执行：

```
CMake: Delete Cache and Reconfigure
```

或者直接删除 `build/Debug` 文件夹再重新配置。

如果不想每次都手动改缓存，建议把测试组合写进 `CMakePresets.json` 的
`cacheVariables`，例如：

```json
"cacheVariables": {
    "ENABLE_RS485_TEST": "OFF",
    "ENABLE_MISC_TEST": "OFF",
    "ENABLE_SPI_TEST": "OFF",
    "ENABLE_I2C_TEST": "OFF",
    "ENABLE_ADC_TEST": "OFF",
    "ENABLE_CAN_TEST": "ON"
}
```


## 希望大家可以总结测试结果

**例**：
|外设|**2026G4**|**石stm32g474**|**苏stm32g474**|
|:---:|:---:|:---:|:---:|
|LED| 稳定 | 稳定 | 稳定 |
|key| 稳定 | 稳定 | 稳定 |
|UART| 稳定 | 稳定 | 稳定 |
|CAN| 稳定 | 待测试 | 待测试 |
|RS485| 稳定 | 待测试 | ✔️ |
|SPI| 稳定 | ✔️ | 待测试 |
|PWM| 稳定 | 待测试 | 待测试 |
|ADC| 稳定 | 待测试 | 待测试 |
2026/11/22
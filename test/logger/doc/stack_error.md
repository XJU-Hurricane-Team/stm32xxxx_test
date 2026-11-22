# 开启 `%f` 后日志完全没有输出（栈溢出）

## 现象

- 未启用 newlib-nano 浮点格式化时，日志能正常输出，但 `%f` 被跳过：

  ```text
  0 [I] MAIN :  start...
  ```

- 按下面方式启用浮点格式化后，**完全没有日志输出**：

  ```cmake
  target_link_options(logger INTERFACE -Wl,-u,_printf_float)
  ```

- 构建、链接均正常，map 里也能看到 `_printf_float`，但烧录后 UART 没有任何输出。

## 环境

- MCU：STM32G474
- RTOS：FreeRTOS + CMSIS-RTOS2
- C 库：newlib-nano（`--specs=nano.specs`）
- 日志方案：静态队列 + 静态 logger 任务，生产者在各自任务中调用 `vsnprintf` 后入队
- 后端：UART5 + DMA 发送

## 根因

### 1. newlib-nano 默认不支持 `%f`

newlib-nano 的 `vsnprintf` 默认不包含浮点转换。`%f` 不会报错，而是直接不产生字符，所以会看到：

```c
LOGT_I("%f start...", 3.14f);
```

实际格式化成：

```text
 start...
```

### 2. 启用 `_printf_float` 后，浮点转换路径需要更多栈

`-Wl,-u,_printf_float` 会把下面的代码链接进来：

```text
vsnprintf
  -> _svfprintf_r
    -> _printf_float (weak)
      -> _dtoa_r
        -> _malloc_r
          -> _sbrk_r
            -> _sbrk
```

相比整数格式化，这条路径的栈占用明显增加。

### 3. 第一条浮点日志运行在栈很小的 `defaultTask` 中

`user_init()` 由 CubeMX 生成的 `StartDefaultTask` 调用，而原来的任务栈是：

```c
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 128 * 4
};
```

CMSIS-RTOS2 的 `stack_size` 单位是**字节**，所以这里只有 **512 字节**。

同时，日志生产路径本身也要占栈：

```text
user_init              16 B
  logger_post_tag      24 B
    logger_vpost      136 B
      vsnprintf         外部库，浮点路径再叠加数百字节
```

仅 `logger_vpost()` 就已经 136 字节，再叠加 `vsnprintf`、`_svfprintf_r`、`_printf_float`、`_dtoa_r` 等，512 字节不够用，发生栈溢出。

`FreeRTOSConfig.h` 中：

```c
#define configCHECK_FOR_STACK_OVERFLOW  2
```

但 `vApplicationStackOverflowHook()` 是空实现，所以现场没有明确提示，表现为直接 hardfault / 不再输出。

## 修复

### 1. 增大 `defaultTask` 栈

`Core/Src/app_freertos.c`：

```c
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .priority = (osPriority_t) osPriorityNormal,
  .stack_size = 1024 * 4   /* 4096 字节 */
};
```

注意：CMSIS-RTOS2 的 `stack_size` 是字节数。

### 2. 增大会打印浮点日志的任务栈

`user/user.c`：

```c
xTaskCreate(test_task, "test_task", 1024, NULL, 4, &Test_Task_h);
```

FreeRTOS `xTaskCreate()` 的栈深度单位是 `StackType_t`（本工程为 4 字节），所以 `1024` 约等于 **4096 字节**。

### 3. 确认浮点支持真正传到了最终可执行文件

`logger` 是静态库，本身没有链接步骤，链接选项必须通过 `INTERFACE` 传播：

```cmake
# user/components/logger/CMakeLists.txt
option(enable_float_output "是否启用浮点输出" ON)

if(enable_float_output)
    target_link_options(logger INTERFACE -Wl,-u,_printf_float)
endif()
```

不要写成：

```cmake
# 错误：静态库的 PRIVATE 链接选项不会传给最终可执行文件
target_link_options(logger PRIVATE -u _printf_float)
```

也不要写成：

```cmake
# 错误：EQUAL 是数值比较，ON 不是数字，条件为 false
if(${enable_float_output} EQUAL ON)
```

## 验证

重新构建：

```powershell
cmake --build build/Debug
```

确认最终链接命令包含浮点选项：

```powershell
Select-String -Path build/Debug/build.ninja -Pattern '_printf_float'
```

```text
LINK_FLAGS = ... -Wl,-u,_printf_float
```

确认 map 中包含浮点相关符号：

```powershell
Select-String -Path build/Debug/mcu2linux.map -Pattern '_printf_float'
```

```text
0x08000c1c                _printf_float
```

烧录后应能看到类似输出：

```text
0 [I] MAIN : 3.140000 start...
```

## 经验总结

1. **浮点格式化发生在调用日志宏的任务里**，不是 logger 任务里。
   因此，哪个任务调用 `LOGT_I("%f", ...)`，哪个任务就需要更大的栈。

2. `logger_vpost()` 自身约占 136 字节栈（`.su` 文件可查），
   再加上 `vsnprintf` 和浮点转换，建议调用浮点日志的任务至少预留 2–4 KB 栈。

3. 可以用 `uxTaskGetStackHighWaterMark()` 观察高水位，保留 25%–50% 余量：

   ```c
   UBaseType_t watermark = uxTaskGetStackHighWaterMark(NULL);
   ```

4. 发布版本如果不需要浮点日志，建议关闭 `enable_float_output`，可节省约 16 KB Flash。

5. 如果 RAM 紧张，可以考虑：
   - 用整数/定点数代替 `%f`；
   - 自己实现轻量浮点转字符串；
   - 避免在高优先级、小栈任务中打印浮点日志。

6. 建议完善 `vApplicationStackOverflowHook()`，至少翻转一个 LED 或触发复位，
   否则栈溢出时很难定位。

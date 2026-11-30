# 各种电机的测试例程

## 介绍

各电机驱动在 `motor/` 里，各电机的测试程序在 `motor_tests/` 里。

### 支持的电机

* GM6020
* GM3508
* M2006
* 达妙电机（Damiao，默认 J4310）

## 使用方法

1. 在 CubeMX 中启用 FDCAN，并配置好引脚与波特率
   - DJI 电机使用 **1 Mbps**。当前 `test.ioc` 里的 FDCAN 分频参数算出来约
     3.54 Mbps，需要在 CubeMX 里改好（例如 Prescaler = 10、Seg1 = 14、
     Seg2 = 2，具体以 CubeMX 显示的 1 Mbps 为准）。
   - CAN 初始化本身由 CubeMX 生成，测试程序只负责启动外设、配置全局滤波器
     和收发数据。
2. 在上一层的 `CMakeLists.txt` 打开 `ENABLE_CAN_TEST`。
3. 在 `can_test/CMakeLists.txt` 中选择 CAN 并打开需要测试的电机：
   - `CAN_TEST_CAN_NUM`：测试使用的 FDCAN 编号，`1` / `2` / `3`（默认 `1`）
   - `ENABLE_GM6020_TEST`（默认 ON）
   - `ENABLE_GM3508_TEST`
   - `ENABLE_M2006_TEST`
   - `ENABLE_DAMIAO_TEST`

> CubeMX 的 **NVIC** 里必须勾选所用 FDCAN 的 interrupt 0 和 interrupt 1
> （例如用 CAN1 就勾选 FDCAN1_IT0/IT1），否则只能发送、收不到反馈。
> 优先级保持 5 或更大的数值（不要设成 0~4）。
4. 按实际接线修改 `motor_tests/*.c` 顶部的 CAN、ID、幅值等宏。
5. 接上电机重新编译烧录。

> 注意：M3508 与 M2006 共用 `0x201~0x208` 反馈 ID，不要在同一路 CAN 上
> 同时打开这两个测试。

## 文件说明

* `can_main_test.c`：CAN 接收表、FDCAN 启动、按 CMake 开关启动电机测试。
* `motor/can_list/can_port.c`：CubeMX FDCAN 句柄到 `can_list` 的适配层，
  提供 `can_selected_t`、`can_send_message()` 和全局滤波器/启动配置。
* `motor_tests/*.c`：各电机的测试任务，默认以缓慢三角波驱动并周期打印反馈。

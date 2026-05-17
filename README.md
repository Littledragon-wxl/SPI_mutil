# SPI MCU-Sensor Demo

这是一个面向初学者的教学项目，用一个 MCU 通过 SPI 与 `LIS3DH` 三轴加速度计通信，帮助你把 SPI 原理和实际驱动代码对应起来。

项目重点不是某一款开发板，而是 MCU 和传感器之间最常见的 SPI 通信模式：

- MCU 作为 `Master`
- 传感器作为 `Slave`
- 使用 `SCK / MOSI / MISO / CS`
- 通过“读写寄存器”的方式完成初始化和采样

## 你能学到什么

- SPI 的 4 根核心信号线分别做什么
- 为什么 SPI 需要片选 `CS`
- 什么是 `CPOL / CPHA`
- MCU 访问传感器寄存器时，读写命令字节通常怎么组织
- 为什么很多传感器都要先读 `WHO_AM_I`
- 如何把底层 SPI 驱动和上层传感器驱动分层

## 目录结构

```text
.
|-- README.md
|-- BUILD.bazel
|-- CMakeLists.txt
|-- MODULE.bazel
|-- docs
|   |-- bazel_build_guide.md
|   |-- multi_mcu_porting_strategy.md
|   |-- shared_spi_multi_device_guide.md
|   |-- stm32_hal_porting_guide.md
|   `-- spi_sensor_guide.md
|-- include
|   |-- lis3dh.h
|   |-- matrix_led.h
|   |-- stm32_demo_board.h
|   |-- stm32_shared_spi_demo.h
|   |-- stm32_spi_port.h
|   `-- spi_hal.h
|-- third_party
|   `-- docs_manifest.yaml
`-- src
    |-- lis3dh.c
    |-- matrix_led.c
    |-- spi_hal.c
    |-- stm32_shared_spi_demo.c
    |-- stm32_spi_port.c
    `-- main.c
```

## 建议阅读顺序

1. 先看 `docs/spi_sensor_guide.md`，建立 SPI 通信全局概念
2. 再看 `docs/shared_spi_multi_device_guide.md`，理解一条 SPI 总线为什么能挂多个设备
3. 再看 `docs/stm32_hal_porting_guide.md`，理解 STM32 HAL 适配层怎么接
4. 再看 `docs/multi_mcu_porting_strategy.md`，理解后续为什么还能扩展到多 MCU
5. 再看 `docs/bazel_build_guide.md`，理解 Bazel 是怎样描述这个工程的
6. 再看 `third_party/docs_manifest.yaml`，知道这个项目依赖哪些第三方文档
7. 接着看 `include/spi_hal.h`，理解共享总线和设备对象的抽象接口
8. 然后看 `src/lis3dh.c` 和 `src/matrix_led.c`，理解两个设备如何挂到同一总线上
9. 最后看 `src/stm32_spi_port.c` 和 `src/stm32_shared_spi_demo.c`

## 桌面示例与 STM32 适配

这个项目现在同时保留了两类入口：

- `src/main.c`
  这是桌面/教学版入口，带软件模拟设备，便于先理解架构
- `src/stm32_shared_spi_demo.c`
  这是 STM32 HAL 适配版示例，便于接入 CubeMX 工程

### 可选：作为桌面示例编译

因为 `src/main.c` 内置了一个软件模拟的 `LIS3DH`，所以这个项目也可以当作普通 C 程序在桌面环境编译，用来观察主流程和驱动调用关系。

```bash
cmake -S . -B build
cmake --build build
```

运行后，你会看到：

- 先读出 `WHO_AM_I = 0x33`
- 再连续打印几组 XYZ 加速度样本

## 可选：使用 Bazel 构建

项目根目录已经增加了 Bazel 构建文件：

- `BUILD.bazel`
- `MODULE.bazel`

如果你的环境已经安装 Bazel，可以执行：

```bash
bazel build //:spi_sensor_demo
bazel run //:spi_sensor_demo
```

具体说明见 `docs/bazel_build_guide.md`。

## 第三方文档 manifest

这个项目没有引入第三方源码库，但它依赖若干官方文档来支撑学习和移植。  
这些文档不参与编译，因此单独用 manifest 描述，而不是放进构建依赖里。

对应文件：

- `third_party/docs_manifest.yaml`

这个 manifest 主要描述：

- 需要参考哪些官方资料
- 每份资料的用途
- 阅读时建议重点看哪些章节

## SPI 在这个项目里的角色

这个项目现在把 SPI 分成三层：

- 总线层：负责共享的 SPI 传输和延时
- 设备层：负责各自的 `CS`
- 驱动层：负责“这个传感器或灯驱动器的寄存器怎么读、怎么写、怎么解析”

这样做的好处是：

- 一条 SPI 总线上可以挂多个设备
- 换 MCU 时，设备驱动几乎不用改
- 换某一个从设备时，其他设备驱动几乎不用改

## 一个典型 SPI 读寄存器流程

以读 `WHO_AM_I` 寄存器为例：

1. MCU 拉低传感器 `CS`
2. MCU 通过 `MOSI` 发送“读命令 + 寄存器地址”
3. 传感器在 `MISO` 上返回寄存器内容
4. MCU 拉高 `CS`，本次事务结束

在 `LIS3DH` 中，读寄存器时需要把命令字节最高位置 1，因此：

- `0x0F` 是 `WHO_AM_I` 地址
- `0x8F` 表示“读取地址 0x0F”

## 代码核心观察点

你可以重点看下面几个函数：

- `lis3dh_read_reg()`：单字节读寄存器
- `lis3dh_write_reg()`：单字节写寄存器
- `lis3dh_read_regs()`：连续读多个寄存器
- `lis3dh_config_default()`：配置输出数据率、量程、分辨率
- `lis3dh_read_xyz()`：读取 XYZ 三轴原始数据并转换为 g 值
- `matrix_led_apply_zone_pattern()`：向矩阵灯驱动器写一组灯区亮度
- `board_cs_low()/board_cs_high()`：演示同一条 SPI 总线如何切换不同从设备

## 如何迁移到你的 MCU 工程

如果你只是阅读通用架构，主要看：

- `src/main.c`
- `include/spi_hal.h`
- `src/lis3dh.c`
- `src/matrix_led.c`

如果你要接入真实 STM32 工程，主要看：

- `include/stm32_spi_port.h`
- `src/stm32_spi_port.c`
- `include/stm32_demo_board.h`
- `src/stm32_shared_spi_demo.c`

现在这个项目已经提供了 STM32 HAL 端口层，不需要再把 `HAL_SPI_TransmitReceive()` 直接塞进设备驱动里。  
如果以后要扩展到别的 MCU，也建议继续沿用“通用驱动 + 平台端口层”的方式。

## 适合继续扩展的方向

- 增加 SPI 错误处理和超时
- 增加传感器中断引脚 `INT1 / INT2`
- 增加 FIFO 读取
- 将阻塞式 SPI 改成 DMA 方式
- 将矩阵灯驱动器替换成你的真实 LED driver
- 为共享 SPI 总线增加 RTOS 互斥锁或事务调度
- 将示例换成你实际使用的传感器
- 新增 NXP/ESP32/Nordic 等平台端口层

详细说明见：

- `docs/spi_sensor_guide.md`
- `docs/shared_spi_multi_device_guide.md`
- `docs/stm32_hal_porting_guide.md`
- `docs/multi_mcu_porting_strategy.md`

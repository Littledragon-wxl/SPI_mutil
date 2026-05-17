# STM32 HAL 适配说明

## 1. 这次改动的目标

这次不是把整个项目改成“只能跑在 STM32 上”，而是把项目拆成：

- 通用驱动层
- STM32 HAL 适配层

这样你现在可以直接看 STM32 版本，后面再做别的 MCU 适配时，也不用改动传感器驱动和矩阵灯驱动。

## 2. 现在项目里哪些文件是 STM32 相关的

- `include/stm32_spi_port.h`
- `include/stm32_demo_board.h`
- `include/stm32_shared_spi_demo.h`
- `src/stm32_spi_port.c`
- `src/stm32_shared_spi_demo.c`

这些文件共同组成 STM32 HAL 端口层。

## 3. 分层关系

### 通用层

- `include/spi_hal.h`
- `src/spi_hal.c`
- `src/lis3dh.c`
- `src/matrix_led.c`

这些文件不依赖 STM32。

### STM32 适配层

- `src/stm32_spi_port.c`

这里把通用 `spi_bus_t` / `spi_device_t` 映射到：

- `HAL_SPI_TransmitReceive()`
- `HAL_SPI_Transmit()`
- `HAL_SPI_Receive()`
- `HAL_GPIO_WritePin()`
- `HAL_Delay()`

### STM32 示例应用层

- `src/stm32_shared_spi_demo.c`

这里演示如何在一个 STM32 SPI 外设上，同时挂：

- `LIS3DH`
- `Matrix LED Driver`

## 4. 为什么没有把 STM32 代码直接写进驱动里

因为如果你把 `HAL_SPI_TransmitReceive()` 直接写进 `lis3dh.c`，那这个驱动就被 STM32 绑死了。  
以后你再想迁移到：

- NXP
- ESP32
- Nordic
- Renesas

就得把驱动重写一遍。

现在的做法是：

- 驱动只认 `spi_device_t`
- STM32 端口层负责把 `spi_device_t` 翻译成 HAL 调用

这才是后续多 MCU 适配的正确方向。

## 5. 你在 STM32CubeMX 工程里怎么接入

### 第一步

先用 CubeMX 生成基础工程，至少包括：

- GPIO
- 一个 SPI 外设，例如 `SPI1`

### 第二步

确认 `main.h` 能提供：

- `SPI_HandleTypeDef`
- `GPIO_TypeDef`
- `HAL` 相关声明

### 第三步

修改 `include/stm32_demo_board.h` 里的映射关系，例如：

- `SPI_SENSOR_DEMO_HSPI`
- `LIS3DH_SPI_CS_GPIO_Port`
- `LIS3DH_SPI_CS_Pin`
- `MATRIX_LED_SPI_CS_GPIO_Port`
- `MATRIX_LED_SPI_CS_Pin`

### 第四步

在你自己的 `main.c` 中，在完成这些初始化之后调用：

- `stm32_shared_spi_demo_init()`

这些初始化通常是：

- `HAL_Init()`
- 时钟初始化
- `MX_GPIO_Init()`
- `MX_SPI1_Init()`

### 第五步

在主循环中周期性调用：

- `stm32_shared_spi_demo_process()`

## 6. 典型接入方式

类似下面这样：

```c
#include "main.h"
#include "stm32_shared_spi_demo.h"

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_SPI1_Init();

    stm32_shared_spi_demo_init();

    while (1) {
        stm32_shared_spi_demo_process();
    }
}
```

这个例子里的 `SystemClock_Config()`、`MX_GPIO_Init()`、`MX_SPI1_Init()` 通常来自你自己的 CubeMX 工程。

## 7. 为什么这里用了 board mapping header

`include/stm32_demo_board.h` 的作用是把“驱动示例”和“实际板子引脚”隔开。  
也就是说：

- 驱动和应用逻辑不直接写死某个具体引脚
- 板级映射单独维护

这是以后切换不同 STM32 板卡时最省事的做法。

## 8. 如果以后要切 STM32F4、G4、H7，会不会推倒重来

一般不会。  
如果你仍然使用 STM32Cube HAL，那么多数情况下只需要调整：

- SPI handle，例如 `hspi1` 或 `hspi2`
- CS 引脚映射
- 时钟和 GPIO 初始化

驱动层本身通常不需要改。

## 9. 默认还能不能做多 MCU 适配

可以，而且现在这个结构就是为这件事准备的。

最简单的扩展方式是后续继续新增：

- `src/nxp_spi_port.c`
- `src/esp32_spi_port.c`
- `src/nordic_spi_port.c`

然后让它们分别去实现同样的 `spi_bus_t` / `spi_device_t` 接口。

这样：

- `lis3dh.c` 不变
- `matrix_led.c` 不变
- 只换平台端口层

## 10. 一句话结论

现在这个项目已经有 STM32 HAL 适配版本了，但它不是“把所有代码都写死成 STM32”，而是“在通用驱动外面套了一层 STM32 端口层”。  
这正是后面做多 MCU 适配时最稳妥的结构。

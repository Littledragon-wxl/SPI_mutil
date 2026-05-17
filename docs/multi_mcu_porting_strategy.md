# 多 MCU 适配策略

## 1. 可以做，而且现在就已经具备这个方向

你刚才问“后面有没有可能做多 MCU 的适配”。  
答案是：可以，而且这个项目现在的结构已经是在为这件事铺路。

核心原则是：

- 协议驱动不要直接依赖某一家 MCU SDK
- MCU 差异集中在端口层

## 2. 哪些层应该稳定，哪些层应该变化

### 尽量稳定的层

- `src/lis3dh.c`
- `src/matrix_led.c`
- `include/spi_hal.h`

这些层描述的是：

- 传感器寄存器协议
- 灯驱动寄存器协议
- 总线抽象接口

它们不应该因为 MCU 改变而频繁重写。

### 可以变化的层

- `src/stm32_spi_port.c`
- 未来的 `src/nxp_spi_port.c`
- 未来的 `src/esp32_spi_port.c`

这些层描述的是：

- 某家 MCU 的 SPI 外设怎么发数据
- 某家 MCU 的 GPIO 怎么拉低 CS
- 某家 MCU 的延时怎么做

这部分本来就应该平台相关。

## 3. 推荐的目录思路

如果项目继续长大，可以进一步整理成：

```text
include/
  spi_hal.h
  lis3dh.h
  matrix_led.h
  ports/
    stm32_spi_port.h
    nxp_spi_port.h
src/
  lis3dh.c
  matrix_led.c
  spi_hal.c
  ports/
    stm32_spi_port.c
    nxp_spi_port.c
    esp32_spi_port.c
apps/
  stm32_shared_spi_demo.c
  nxp_shared_spi_demo.c
```

这会更适合长期维护。

## 4. 新增一个 MCU 适配时的步骤

例如以后加 NXP SDK，一般做这几步：

1. 新建 `nxp_spi_port.c/.h`
2. 用 NXP SDK 实现 SPI 传输、CS 控制、延时
3. 保持 `spi_bus_t` / `spi_device_t` 接口不变
4. 新建一个 `nxp` 平台示例入口
5. 驱动层保持不动

这就是最省成本的迁移方式。

## 5. 什么时候驱动层也会被迫修改

有，但一般不是因为 MCU 变了，而是因为设备约束变了，例如：

- 某个 MCU 只能做 8-bit 传输，而你以前用了特殊的 16-bit 打包
- DMA/中断模式要求你把阻塞式事务改成异步式
- 某些时序约束要求在事务前后加精细延时

即便如此，也应优先扩展抽象接口，而不是把平台代码直接塞进设备驱动。

## 6. 对汽车项目特别重要的一点

汽车项目里后期平台迁移并不少见。  
如果一开始把平台 SDK 和外设驱动写死在一起，后面切换：

- 主控型号
- SoC 版本
- 供应商平台

代价会非常高。

所以从一开始就坚持：

- 协议驱动独立
- 平台端口层独立
- 板级映射独立

是非常值得的。

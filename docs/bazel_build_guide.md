# Bazel 构建说明

## 1. 这个项目为什么也适合 Bazel

这个示例项目虽然很小，但结构已经具备典型嵌入式驱动分层：

- `src/lis3dh.c` 是设备驱动层
- `src/main.c` 是应用入口层
- `include/` 放公共头文件

这类结构很适合用 Bazel 描述，因为 Bazel 强调：

- 目标边界清晰
- 依赖关系显式
- 构建可复用

在这个项目里，Bazel 的拆分方式是：

- `:spi_hal` 对应共享 SPI 抽象层
- `:lis3dh_driver` 对应传感器驱动库
- `:matrix_led_driver` 对应矩阵灯驱动器库
- `:spi_sensor_demo` 对应最终可执行程序

## 2. 项目中新增了哪些 Bazel 文件

### `MODULE.bazel`

用于声明这是一个 Bazel 模块。  
这个项目没有额外第三方代码依赖，因此内容保持最小化。

### `BUILD.bazel`

用于定义构建目标：

- `cc_library(name = "spi_hal")`
- `cc_library(name = "lis3dh_driver")`
- `cc_library(name = "matrix_led_driver")`
- `cc_binary(name = "spi_sensor_demo")`

这和项目的代码分层是一一对应的。

## 3. BUILD.bazel 是怎么映射代码结构的

### `spi_hal`

这个目标包含：

- 源文件：`src/spi_hal.c`
- 头文件：`include/spi_hal.h`

它的职责是描述“共享 SPI 总线”和“挂在总线上的设备”之间的通用边界。

### `lis3dh_driver`

这个目标包含：

- 源文件：`src/lis3dh.c`
- 头文件：`include/lis3dh.h`

之所以把它做成 `cc_library`，是因为这部分逻辑本质上是一个可复用驱动模块。

### `matrix_led_driver`

这个目标包含：

- 源文件：`src/matrix_led.c`
- 头文件：`include/matrix_led.h`

它表示共享 SPI 总线上的第二个从设备驱动。

### `spi_sensor_demo`

这个目标包含：

- 源文件：`src/main.c`
- 依赖：`:spi_hal`
- 依赖：`:lis3dh_driver`
- 依赖：`:matrix_led_driver`

所以应用层不直接重新声明底层头文件，而是通过依赖关系拿到共享总线和多个设备驱动能力。

## 4. 如何使用 Bazel 构建

如果你的环境已经安装 Bazel，可以在项目根目录执行：

```bash
bazel build //:spi_sensor_demo
```

构建完成后，可以运行：

```bash
bazel run //:spi_sensor_demo
```

## 5. 这个示例程序运行时会看到什么

当前 `src/main.c` 内置了一个软件模拟的 `LIS3DH` 传感器和一个软件模拟的矩阵灯驱动器，因此在桌面环境下运行时，预期逻辑是：

1. 读取 `WHO_AM_I`
2. 读取矩阵灯驱动器 ID
3. 完成默认配置
4. 连续输出几组 XYZ 样本
5. 根据样本刷新一组灯区亮度

这让 Bazel 版本不仅能“编过”，也能作为教学示例运行。

## 6. 如果迁移到真实 MCU 工程，Bazel 文件怎么改

如果你将来把这个项目迁移到真实 MCU SDK，通常需要改两类内容。

### 第一类：源码组织

你可能会新增：

- 板级 SPI 驱动文件
- GPIO 驱动文件
- 时钟和启动文件
- 厂商 SDK 头文件目录

这时可以继续保留 `lis3dh_driver` 这个库目标，再增加新的底层库目标，例如：

- `:board_hal`
- `:mcu_startup`

然后让 `spi_sensor_demo` 依赖这些目标。

### 第二类：工具链

当前这个 Bazel 文件更适合“桌面 C 编译器”场景。  
如果切换到真实 MCU 交叉编译，还需要配置：

- 目标 CPU 架构
- 交叉编译器
- 链接脚本
- 启动文件
- 编译选项和宏定义

这通常会引入额外的 Bazel C/C++ toolchain 配置。

## 7. 这个项目为什么没有在 Bazel 中声明第三方源码依赖

因为这个教学项目当前没有引入外部代码库，只有“推荐参考的第三方文档”。  
这些文档不会参与编译，因此不应放在 `deps` 中，而应通过单独的 manifest 进行管理。

对应文件见：

- `third_party/docs_manifest.yaml`

## 8. 如何理解这个文档 manifest

这个 manifest 的目标不是下载文档，而是描述：

- 这个项目建议参考哪些官方资料
- 每份资料解决什么问题
- 阅读时重点看哪些章节

这样做的好处是：

- 文档依赖清晰
- 后续更换传感器时容易维护
- 可以被脚本读取，用于生成文档索引或检查清单

## 9. 推荐搭配阅读

建议按下面顺序阅读：

1. `docs/spi_sensor_guide.md`
2. `docs/bazel_build_guide.md`
3. `third_party/docs_manifest.yaml`
4. `src/lis3dh.c`
5. `src/matrix_led.c`
6. `src/main.c`

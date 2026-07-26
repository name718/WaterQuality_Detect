# WaterQuality_Detect 项目结构说明文档

本项目为基于 **STM32F103C8T6**（Cortex-M3 内核，72MHz 主频）的水质检测系统开发工程。项目放弃了重型 HAL 库，采用 **纯 CMSIS 寄存器级** 方式编写驱动与应用逻辑。

---

## 📁 目录与文件结构一览

```text
WaterQuality_Detect/
├── Core/                        # 核心应用代码与中断处理
│   ├── Inc/                     # 头文件目录
│   │   ├── main.h               # 全局主要头文件
│   │   └── stm32f1xx_it.h       # 中断服务函数头文件
│   ├── Src/                     # 源文件目录
│   │   ├── main.c               # 主程序入口 & 时钟初始化
│   │   ├── stm32f1xx_it.c       # Cortex-M3 异常与外设中断服务程序
│   │   ├── system_stm32f1xx.c   # CMSIS 系统底层初始化
│   │   ├── syscalls.c           # Newlib C标准库系统调用 (支持 printf)
│   │   └── sysmem.c             # Newlib 内存分配管理 (支持 malloc)
│   └── Startup/                 # 芯片启动代码
│       └── startup_stm32f103c8tx.s # 汇编启动文件（中断向量表 & 堆栈初始化）
├── Drivers/                     # 芯片底层驱动支持
│   └── CMSIS/                   # ARM Cortex-M3 & ST 官方 CMSIS 寄存器头文件
│       ├── Device/ST/STM32F1xx/ # STM32F1 系列外设寄存器结构体定义 (stm32f103xb.h)
│       └── Include/             # 内核接口头文件 (core_cm3.h, cmsis_gcc.h 等)
├── Hardware/                    # MCU 外设与板级驱动
│   ├── ADC/                     # PA0/PA1 ADC1 寄存器级驱动
│   ├── I2C/                     # 软件模拟 I2C 驱动 (PB6/PB7)
│   └── OLED/                    # SSD1306 OLED 显示驱动
├── Sensors/                     # 传感器采样、滤波和标定逻辑
│   ├── PH/                      # pH 传感器模块 (PA0)
│   └── TDS/                     # TDS 传感器模块 (PA1)
├── Application/                 # 水质检测应用流程与页面显示
├── doc/                         # 项目文档目录
│   └── project_structure.md     # 本文档：项目结构与文件说明
├── build/                       # 编译输出目录 (运行 make 后自动生成)
│   ├── WaterQuality_Detect.elf  # 带调试信息的 ELF 镜像文件
│   ├── WaterQuality_Detect.hex  # Intel HEX 烧录文件
│   └── WaterQuality_Detect.bin  # 纯二进制 BIN 烧录文件
├── .clangd                      # Zed / VS Code clangd 语言服务器配置
├── compile_commands.json        # C/C++ 编译数据库 (供 Zed/clangd 提供精准代码跳转与补全)
├── Makefile                     # GNU Make 构建工具脚本 (使用 arm-none-eabi-gcc 编译)
├── STM32F103C8TX_FLASH.ld       # GCC 链接脚本 (配置 Flash 64KB 与 RAM 20KB 内存映射)
└── WaterQuality_Detect.ioc      # STM32CubeMX 配置文件 (保留作为管脚分配参考)
```

---

## 📄 各目录与文件详细说明

### 1. `Core/` — 核心应用代码

* **`Core/Inc/main.h`**
  包含项目全局通用的头文件，已配置包含 CMSIS 核心定义 `#include "stm32f1xx.h"`，并声明全局函数原型（如 `Error_Handler`）。
* **`Core/Inc/stm32f1xx_it.h`**
  各种中断服务例程（ISR）的函数声明文件。
* **`Core/Src/main.c`**
  主逻辑入口。内置 `RCC_HSE_72M_Init()` 寄存器时钟配置函数（开启 HSE 8MHz 晶振、配置 Flash 2Wait-State 延时、使能 PLL 9倍频得到 72MHz 系统主频），以及 `main()` 主循环。
* **`Core/Src/stm32f1xx_it.c`**
  系统内核异常（如 `HardFault_Handler`、`SysTick_Handler`、`NMI_Handler`）和外设中断的实现文件。
* **`Core/Src/system_stm32f1xx.c`**
  CMSIS 规定的系统初始化代码，包含 `SystemInit()`，在系统上电复位后最先被调用。
* **`Core/Src/syscalls.c`**
  针对 GCC / Newlib C 库的 POSIX 系统调用存根实现。支持重定向 `_write` 函数以实现串口 `printf` 打印输出。
* **`Core/Src/sysmem.c`**
  Newlib 堆内存管理器，提供 `_sbrk` 实现，支持 `malloc()` / `free()` 动态内存分配。
* **`Core/Startup/startup_stm32f103c8tx.s`**
  汇编语言编写的芯片启动文件。负责在 CPU 上电时设置初始栈顶指针（MSP）、向量表（Vector Table）、初始化 `.data` 和 `.bss` 段，并跳转调用 `main()`。

---

### 2. `Drivers/` — 硬件底层接口

* **`Drivers/CMSIS/`**
  ARM 官方及 ST 官方提供的 **CMSIS (Cortex Microcontroller Software Interface Standard)** 标准头文件。
  * **`stm32f103xb.h`**：定义了 STM32F103C8T6 所有外设寄存器的物理地址结构体（如 `RCC->CR`, `GPIOA->CRL`, `USART1->DR` 等）及位掩码常量。
  * **`core_cm3.h`**：定义了 Cortex-M3 内核寄存器（NVIC, SysTick, SCB 等）及底层汇编指令封装。

---

### 3. 构建工具与编辑器配置

* **`Makefile`**
  采用 `arm-none-eabi-gcc` 工具链编写的构建脚本。在终端中输入 `make` 即可快速完成整个项目的编译与二进制文件生成；输入 `make clean` 可清理编译产物。
* **`STM32F103C8TX_FLASH.ld`**
  链接脚本，告知编译器芯片的物理内存布局（Flash 始于 `0x08000000` 大小 64KB，SRAM 始于 `0x20000000` 大小 20KB），并将编译出的代码与数据精准放入指定段中。
* **`.clangd` & `compile_commands.json`**
  专为 **Zed** (及 VS Code) 编辑器提供的语言服务器（LSP）配置文件。解决跨平台交叉编译时找不到头文件、误报红线的问题，提供高精度的代码补全与语法高亮。
* **`WaterQuality_Detect.ioc`**
  STM32CubeMX 工程文件，保留用于查看引脚分配及外设配置参考。

---

## 🚀 编译与使用方法

在 **Zed 编辑器** 的内置终端（快捷键 `Ctrl + ~`）或系统终端中：

```bash
# 编译项目
make

# 清理构建产物
make clean
```

编译成功后，产物将生成在 `build/` 目录下：
* `WaterQuality_Detect.bin`（用于 ST-Link / J-Link / 串口 ISP 烧录）
* `WaterQuality_Detect.hex`（用于上位机烧录）

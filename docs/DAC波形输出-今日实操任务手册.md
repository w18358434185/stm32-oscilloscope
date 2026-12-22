# DAC 波形输出 · 今日实操任务手册

> 目标：**今天只跑通 DAC**，把波形从 PA4 输出出去。ADC 留到下一轮。
> 依据：`FreeRTOS开发板电路图.pdf`（7 页，重点第 1 页 MCU、第 2 页 Power、第 3 页 AWG）、当前工程 `G:/STM32_Oscilloscope/12_15_1.0`、STM32F103RCT6 参考手册与 ST AN3126。
> 说明：原理图信息来自 PDF 文字层，模块作用与网络标号可确认；涉及电阻数值推导的部分按要求不展开，只讲作用与信号流向。

---

## 0. 今日路线图（每一步要干嘛）

| 步骤 | 我要干嘛 | 产出物 | 通过标准 |
|---|---|---|---|
| S0 动手前盘点 | 确认改哪个工程、现状缺什么、先修已知的编译笔误 | 一份干净的工程 | Build 通过，LED 正常闪烁 |
| S1 看原理图 | 找到 DAC 输出引脚，看懂 AWG 整条信号链 | 引脚结论 + 链路图 | 能说清"PA4 出去后经过哪几级、最后在哪量" |
| S2 配 CubeMX | 开 DAC、DMA、触发定时器，生成代码 | 更新后的 `.ioc` + `MX_DAC_Init/MX_DMA_Init/MX_TIM7_Init` | 生成无报错，PA4 被配成模拟输入 |
| S3 写代码 | 波形表 + DAC/DMA 启动 + 频率计算 | `dac_wave.c/h` 或在 USER CODE 区 | 编译链接通过 |
| S4 写测试程序 | 静态电平 → 调试窗口看数据 → DMA 波形 → 示波器观测 | 分级测试代码 | TP1 上能看到预期电压/波形 |
| S5 收尾 | 记录参数，给 ADC 留接口 | 一页参数表 | 频率/幅度可复现 |

---

## S0 动手前：先把工程现状摸清（5 分钟）

**当前活跃工程是 G 盘这个**（已导入 CubeIDE、已进 Git）：`G:/STM32_Oscilloscope/12_15_1.0`。
E 盘 `E:/FreeRTOS Worksapce/12_15_1.0` 是旧副本，两边 `main.c` 内容已经不一致，别再往 E 盘改。

现状事实（已核对）：

- `.ioc` 里 `Mcu.IPNb=3`，只使能了 NVIC / RCC / SYS；**没有 DAC、没有 DMA、没有波形触发定时器**。
- `stm32f1xx_hal_conf.h` 里 `HAL_DMA_MODULE_ENABLED` 已开，但 **`HAL_DAC_MODULE_ENABLED` 没开**；`Drivers/.../Src/` 下只有 `hal_dma.c`、`hal_tim.c`，**没有 `hal_dac.c`**。
- 时钟：SYSCLK 72MHz，APB1 36MHz（APB1 定时器时钟 72MHz），APB2 72MHz。
- `NVIC.TimeBase=TIM6_IRQn`，**TIM6 已被 HAL 时基占用**，`main.c` 的 `HAL_TIM_PeriodElapsedCallback()` 里 `TIM6 → HAL_IncTick()`。
- FreeRTOS 正常：LED1 1s、LED3 200ms 两个任务 + `vTaskStartScheduler()`。
- `NVIC.ForceEnableDMAVector=true`（DMA 中断向量已允许）。
- HAL 库版本 `STM32Cube FW_F1 V1.8.7`，`.cproject` 里 Debug/Release 的 `../freertos/Inc` 已补齐。

⚠️ **先修一个已知编译坑**：G 盘 `main.c` 里 `vLED1Task` 用了 `GPIO_Pin_3` 和 `LED1_GPIO_Pin`，而 `main.h` 定义的是 `GPIO_PIN_3` / `LED1_Pin`（大写 `PIN`、无 `GPIO_` 中缀）。这两个名字未定义，直接 Build 会报错。动手前先统一成 `LED1_GPIO_Port, LED1_Pin, GPIO_PIN_SET/RESET`，跑一次 Build 确认基线是干净的，再开始加 DAC。

**这一步的意义**：把"编译不过"和"DAC 没配好"两类问题分开，后面出错时能立刻定位。

---

## S1 看原理图，把 DAC 输出引脚找出来

### 1.1 引脚结论

**DAC 输出脚 = `MCU_PA4`，即 STM32F103RCT6 的 PA4 / DAC_OUT1（第 20 脚）。**

两条证据对得上：

- 第 1 页 MCU：`PA4 20`（U6 STM32F103RCT6 的第 20 脚），网络标号 `MCU_PA4` 出现在引脚分组里。
- 第 3 页 AWG：只有一处 MCU 网络标号 `MCU_PA4`，紧挨着 "电压跟随 移位+放大" 的注释；同页还有 `TP1 AWG Test Point` 和 `DC2` 输出插座。

芯片侧对应：F103 的 `DAC_OUT1 = PA4`、`DAC_OUT2 = PA5`，本板 AWG 只用了通道 1（PA4）。PA4 同时也是 `ADC12_IN4` / `SPI1_NSS`，但板上把它接给了 AWG，所以 CubeMX 里必须配成 **DAC_OUT1 / 模拟输入模式**，别被复用功能带偏。

### 1.2 AWG 页完整信号链（第 3 页）

```
MCU_PA4 (DAC_OUT1, 0~3.3V)
   │
   ├─ 电压跟随（U14.1 / U15.1，TLV9062IDR）：阻抗隔离，不让后级拖累 DAC
   │
   ├─ 移位 + 放大：原理图给出公式  ([0-2] - 1) × 2 = [-2, +2]
   │     → 把单极性 0~2V 变成双极性 -2~+2V
   │
   ├─ 手动幅度调节（U10 10kΩ 电位器）
   │
   ├─ 低通滤波器（截止频率 160kHz，C31 100pF 等）
   │     → 注释写明"滤除 DAC 的量化噪声"
   │
   ├─ D5 (PESD5V0S1BBN) TVS 保护
   │
   └─ DC2 输出插座 + TP1 测试点（AGND 参考）
```

同页还有 `+1V`、`+2.5V`、`-2.5V`、`AGND`、`C37~C40` 去耦电容，以及 4 个 TLV9062 运放单元（U14.1/14.2、U15.1/15.2）。`+1V` 来自第 2 页 Power 的参考产生电路，`±2.5V` 来自电荷泵，这两路是模拟部分的供电/参考，**不是 DAC 输出**。

### 1.3 必须记住的三件事

1. **软件写进去的是 0~4095 的数字码，最终插座上出来的是 ±2V 双极性信号**。中间经过移位+放大和手动幅度调节，所以"码值 2048"对应约 0V 输出，不是 1.65V。验证时要按这个映射去想。
2. **量测点选 `TP1 AWG Test Point` 或 `DC2` 输出插座**，地用 **AGND**。直接在 PA4 上量只能看到 0~3.3V 的单极性阶梯，看不到最终波形。
3. **160kHz 低通是有意的**：DAC 输出是阶梯波，含大量高频量化噪声，低通把它抹平。如果波形更新率接近/超过 160kHz，输出会被衰减，别误判成代码错了。

> 数据方向别搞反：AWG 是**输出**链（MCU → 外部），第 6 页 Osc 的 `([-2,+2]+2.5)/2 = 0.25~2.25 → MCU_PA1` 是**采集**链（外部 → MCU）。今天只做前者。

---

## S2 配 CubeMX / `.ioc`：DAC + DMA + 触发定时器

### 2.1 配置清单

| 位置 | 要设成什么 | 为什么 |
|---|---|---|
| `Analog → DAC` | 勾 `OUT1 Configuration (Channel 1)` = PA4 | 板上唯一用到的 DAC 通道 |
| DAC 参数 | `Trigger` = **TIM7 Trigger Out event**；`Output Buffer` 先按默认；`Wave generation` = None | 波形由 DMA 表提供，不用内置噪声/三角波发生器 |
| `DMA` 页 / DAC 设置 | 加 `DAC_CH1` 请求 → **DMA2 Channel3**，方向 Memory→Peripheral，优先级中/高，`Mode = Circular`，数据宽度 **Half Word** | 波形表要循环、半字搬到 `DAC_DHR12R1` |
| `Timers → TIM7` | 使能，`Master Output Trigger (TRGO) = Update Event`，**不开 TIM7 中断** | TRGO 是纯硬件信号，不需要 CPU 干预 |
| `NVIC` | DAC / DMA2_Channel3 中断按需开（调试期可开，用 HAL 回调观察） | 正常工作不依赖中断 |
| `System Core → SYS` | 保持 TIM6 作为 HAL Timebase 不变 | 别动，动了 HAL 时基会乱 |
| 生成代码 | Generate Code | 会补 `HAL_DAC_MODULE_ENABLED`、`hal_dac.c`、`MX_DAC_Init()`、`HAL_DAC_MspInit()` |

**为什么不用 TIM6**：它是 DAC 最常用的触发定时器，但本工程 `.ioc` 里 `NVIC.TimeBase=TIM6_IRQn`，TIM6 已被 `HAL_IncTick()` 占用，再拿它做 TRGO 会和 HAL 时基打架。**改用 TIM7**（同为 DAC 专用基本定时器，TRGO = Update Event）。

**DMA 通道以 CubeMX 生成结果为准**：ST AN3126 与 F103 标准库例程都指向 `DAC_CH1 → DMA2_Channel3`（`DAC_CH2 → DMA2_Channel4`）。网上有些例程写 "DMA1 Stream5 Channel7"，那是 F4/F7 系列的映射，**不适用 F103**，别照抄。生成后去 `stm32f1xx_hal_msp.c` 里核对 `hdma_dac_ch1.Instance` 实际值。

### 2.2 生成后必须核对的三处

1. `Core/Inc/stm32f1xx_hal_conf.h` 出现 `#define HAL_DAC_MODULE_ENABLED`。
2. `Drivers/STM32F1xx_HAL_Driver/Src/` 出现 `stm32f1xx_hal_dac.c`（必要时还有 `..._ex.c`），且 `.cproject`/`subdir.mk` 把它纳入编译。
3. `HAL_DAC_MspInit()` 里：GPIOA 时钟使能、**PA4 配成 `GPIO_MODE_ANALOG`**、DMA2 时钟使能、`HAL_DMA_Init` + `__HAL_LINKDMA`。

> PA4 配成模拟输入是 ST 明确要求的：虽然 DAC 是输出，但先设 AIN 可以避免寄生电流；使能 DAC 通道后引脚会自动连到模拟转换器输出。

### 2.3 关键参数关系（先记住，S3 会用到）

- DAC 时钟来自 APB1；参考电压 `VREF+` 在 LQFP64 上内部连 `VDDA`（板子 ≈ 3.3V），所以 12 位码值 `code` 对应 `V_PA4 ≈ code/4095 × 3.3V`。
- 触发频率：`f_TRGO = 72MHz / ((PSC+1) × (ARR+1))`（TIM7 时钟 = APB1 定时器时钟 = 72MHz）。
- 波形频率：`f_wave = f_TRGO / N`，`N` = 一个周期的采样点数。
- 三者关系链：**TIM7 决定采样率 → TRGO 上升沿触发 DAC → DAC 发 DMA 请求 → DMA 从内存搬下一个半字到 `DAC_DHR12R1` → 3 个 APB1 周期后 `DAC_DOR1` 更新 → PA4 输出电压**。

---

## S3 写 DAC / DMA 代码

### 3.1 分层，别都塞进 main.c

建议新建 `Core/Src/dac_wave.c` + `Core/Inc/dac_wave.h`（记得在 `.cproject` 里确认新目录已在 Source 路径下；放 `Core/Src` 最省事）。职责：

- `dac_wave.h`：波形点数 `WAVE_N`、表 `extern uint16_t waveBuf[WAVE_N]`、启动/停止/改频函数声明。
- `dac_wave.c`：波形表生成、`AWG_Start()`、`AWG_SetFreq()`。
- `main.c`：只在 `USER CODE BEGIN 2` 里调一次 `AWG_Start()`，位置在 `vTaskStartScheduler()` **之前**（硬件初始化不依赖调度器）。

### 3.2 波形表

- 类型 `uint16_t`，12 位右对齐（0~4095），`DAC_ALIGN_12B_R`。
- 中点 2048 = 零电平（经过移位放大后约 0V），峰值别顶到 0/4095，留点余量便于观察。
- 先做三种，便于对比：正弦、三角、方波（或"窗口"数据：一段高平台 + 一段低平台，最容易在示波器上确认 DMA 在搬）。
- `N` 先取 32 或 64，点少、频率低，示波器和调试窗口都好读；跑通后再加大到 128/256 看平滑度。

### 3.3 启动顺序（顺序错了最容易出现"没输出"）

```
1. CubeMX 生成的 MX_DMA_Init() / MX_DAC_Init() / MX_TIM7_Init() 已执行
2. 填好 waveBuf[]
3. HAL_DAC_Start_DMA(&hdac, DAC_CHANNEL_1,
                     (uint32_t*)waveBuf, WAVE_N, DAC_ALIGN_12B_R);
4. HAL_TIM_Base_Start(&htim7);        // 启动 TRGO，波形开始输出
```
`HAL_DAC_Start_DMA` 内部会置 `DMAEN1` 并把 DMA 通道挂上；只有**外部触发（TIM7_TRGO）到达时** DAC 才发 DMA 请求，所以第 4 步之前 PA4 是静默的，这是正常现象。

### 3.4 频率计算与一组稳妥初值

`f_wave = 72MHz / ((PSC+1)(ARR+1) × N)`

起步建议：`PSC=71`（72MHz/72 = 1MHz 计数时钟）、`ARR=999`（TRGO = 1kHz）、`N=32` → **f_wave ≈ 31.25Hz**。
这个频率足够低，万用表能看到电压摆动、示波器能看清完整周期，且远低于 160kHz 低通截止，不会被滤掉。

跑通后按目标频率反推 `ARR`，或固定 `ARR` 改 `N`：例如想要 1kHz 正弦、N=100，则 `f_TRGO` 需 100kHz → `ARR = 72000000/(PSC+1)/100000 - 1`，取 `PSC=0` 时 `ARR=719`。

### 3.5 代码骨架（关键 API，具体实现自己填）

```c
/* dac_wave.h */
#define WAVE_N 32
extern uint16_t waveBuf[WAVE_N];
void AWG_Start(void);
void AWG_SetFreq(uint32_t psc, uint32_t arr);

/* dac_wave.c —— 只列启动骨架 */
void AWG_Start(void)
{
    /* 1. 生成 waveBuf：正弦/三角/方波，12 位右对齐，中点 2048 */
    /* 2. 启动 DAC 通道 1 的 DMA 循环搬运 */
    HAL_DAC_Start_DMA(&hdac, DAC_CHANNEL_1,
                      (uint32_t *)waveBuf, WAVE_N, DAC_ALIGN_12B_R);
    /* 3. 启动 TIM7，TRGO 开始按 1kHz 触发 DAC */
    HAL_TIM_Base_Start(&htim7);
}
```
`hdac`、`htim7` 由 CubeMX 在 `main.c` 里生成（extern 声明在 `main.h` 或 `dac_wave.c` 里补）。

---

## S4 写测试程序：分四级验证

> 你说的"窗口测试"这里按两层都覆盖：调试窗口看数据 + 万用表/示波器看引脚。如果指的是串口打印窗口，板子 MCU 页已引出 `USART1_Tx/Rx = PA9/PA10`，可以加一路打印做辅助，但**不要**用它替代引脚实测。

| 级别 | 做什么 | 观测点 | 通过标准 | 不通过先查 |
|---|---|---|---|---|
| L0 基线 | 修完 S0 笔误后 Build + Debug 下载 | LED1/LED3 | 两灯按 1s/200ms 闪 | 编译报错、`-I../freertos/Inc`、ST-Link 连接 |
| L1 静态电平 | **先别开 DMA**，用 `HAL_DAC_SetValue(..., DAC_ALIGN_12B_R, 0 / 2048 / 4095)` + `HAL_DAC_Start()`，逐个延时几秒 | 万用表量 `TP1`（对 AGND），同时量 PA4 | PA4 三档约 0V / 1.65V / 3.3V；TP1 对应约 -2V / 0V / +2V（受幅度电位器影响） | PA4 是否 AIN、`EN1` 是否置位、`VDDA` 是否正常、幅度电位器位置 |
| L2 窗口看数据 | Suspend 后在 Expressions/Variables 观察 `waveBuf[]`、`hdac`、`hdma_dac_ch1` 的 `Instance`/`State`/`CNDTR` | 调试窗口 | 表数据符合预期；DMA `CNDTR` 在递减/循环；`hdac.State` 为 ready/busy 而非 error | 断点要打在任务运行处；`CNDTR` 不变说明 TRGO 没来或 DMAEN 没置 |
| L3 DMA 波形 | `AWG_Start()` 开启 TIM7 + 循环 DMA | 示波器 `TP1`（对 AGND） | 看到连续正弦/三角/方波，无长时间平顶 | TIM7 是否启动、TRGO=Update、DMA 是否 Circular、数组长度与半字对齐 |
| L4 频率核对 | 改 `ARR` 或 `N`，重算 `f_wave` | 示波器频率测量 | 实测频率与公式一致，改参数后跟随变化 | 定时器时钟是 72MHz 不是 36MHz；`PSC/ARR` 是 +1 生效 |

**L1 是最重要的一级**：它把"DAC 本身能不能输出"和"DMA/TIM7 有没有配合好"彻底分开。L1 过了，后面所有问题都锁定在触发与搬运链路上。

### 排查速查

| 现象 | 优先怀疑 |
|---|---|
| PA4 完全无电压 | PA4 没配 AIN、`HAL_DAC_Start` 没调、DAC 时钟没开 |
| PA4 有电压但 TP1 没有 | 后级模拟链路供电（±2.5V / +1V）、幅度电位器拧到底、DC2 插座接触 |
| 波形是台阶状、有毛刺 | 正常阶梯 + 低通前的量化噪声；提高 N 或看 160kHz 低通后 |
| 输出一段后停住 | DMA 不是 Circular 模式；或触发太快导致 DMA 下溢（`DMAUDR1` 置位） |
| 频率差 2 倍 | TIM7 时钟按 36MHz 算了，实际是 72MHz |
| 触发太快的后果 | `DAC_SR` 的 `DMAUDR1` 置 1、DMA 被自动禁用；需清标志、关 DMAEN、重配 DMA/DAC |

> DMA 下溢是 ST 文档明确指出的：DAC 的 DMA 请求没有缓冲队列，第二个触发到达时若第一个还没被响应，就会置 `DMAUDR1` 并停止搬运。所以 `f_TRGO` 别一上来就设太高。

---

## S5 收尾，给 ADC 留接口

跑通后记一张参数表（写进日志或注释里）：`PSC / ARR / N / f_TRGO / f_wave / 波形类型 / 幅度电位器位置 / TP1 实测峰峰值`。下次改频率直接查表，不用重推。

与 ADC 的边界先划清，**今天不碰**：
- 采集链在第 6 页 Osc：探头 → TVS → 耦合/衰减 → 跟随/增益 → 100kHz 低通 → `0.25~2.25V` 电平移位 → `MCU_PA1 / ADC1_CH1`；触发链 `LM2903 → MCU_PA3 / EXTI`。
- 一个很自然的闭环实验（下一轮）：**AWG 输出接回 Osc 输入，用自己产生的波形去调 ADC + 触发**，这样软硬件都有信号源，不用外部信号发生器。今天先把 DAC 这半边做扎实。

---

## 补充：容易踩的坑（按优先级）

1. **TIM6 冲突**：本工程 TIM6 是 HAL 时基，DAC 触发只能用 TIM7/TIM2/TIM4 等；CubeMX 里别顺手选 TIM6。
2. **`GPIO_Pin_3` / `LED1_GPIO_Pin` 笔误**（已在 S0 列出）：会直接卡住第一次 Build。
3. **PA4 必须模拟输入模式**，且不能同时被配成 `SPI1_NSS` / `ADC12_IN4` 的 GPIO 功能。
4. **`uint16_t` 表 + `DAC_ALIGN_12B_R` + DMA 半字**：三处对齐方式必须一致，否则波形幅度/形状会莫名其妙。
5. **DMA 模式 Circular**：一次搬运完就停是最常见的"只出一段波形"原因。
6. **DMA 通道看生成结果**：F103 是 DMA2_Channel3，别抄 F4 的 "DMA1 Stream5 Channel7"。
7. **输出缓冲 `DAC_OutputBuffer`**：外部已有电压跟随器，两种设置都能试；若发现满幅上不去或带载异常，优先检查这一项。以实测为准，不要照搬某一篇例程。
8. **AGND vs GND**：TP1/DC2 是模拟地参考，量测时地别接错。
9. **FreeRTOS 影响**：DAC+DMA+TIM7 全是硬件自动搬运，不占 CPU，任务调度不影响波形。但**不要在任务里直接改 `waveBuf`**——DMA 正在读它，会产生竞态。要动态换波形，用临界区（`taskENTER_CRITICAL`）或双缓冲 + DMA 完成回调切换。
10. **初始化位置**：`AWG_Start()` 放在 `vTaskStartScheduler()` 之前，避免调度器启动后时序不确定。
11. **观测点别搞混**：PA4 是单极性 0~3.3V，TP1/DC2 是双极性 ±2V（幅度可调），两者数值不同是正常的，不是错误。
12. **160kHz 低通**：波形更新率接近它时输出会衰减，调试初期用低频避开这个变量。

## 补充：为什么要这么设计（理解向 / 面试能讲）

- **为什么用 DMA**：波形表在 RAM，CPU 一个个写 `DHR` 会一直被占用，DMA 让搬运脱离 CPU，FreeRTOS 任务照常跑。这也是"CPU 只负责生成表，硬件负责按节奏送数"的分工。
- **为什么用 TIMx_TRGO 而不是软件触发**：软件触发无法保证等间隔，波形频率会随 CPU 负载抖动；定时器 TRGO 是硬件周期信号，频率只由 `PSC/ARR` 决定，稳定可复现。
- **为什么要有 160kHz 低通**：DAC 输出本质是零阶保持的阶梯波，频谱里有采样频率附近的高频镜像/量化噪声，低通把它滤掉得到平滑模拟波形。
- **为什么要移位+放大**：MCU 只能出单极性 0~3.3V，而示波器/信号源场景习惯用双极性信号，所以 `([0-2]-1)×2 = [-2,+2]` 把单极性映射成 ±2V。
- **DMA 下溢是什么**：DAC 的 DMA 请求没有队列，触发太密会导致数据没来得及搬，硬件置 `DMAUDR` 并停搬运——本质是"生产者（TRGO）快于搬运者（DMA）"。

## 完成检查清单

- [ ] S0 笔误已修，Build 通过，LED 正常闪烁
- [ ] 能说出 DAC 输出脚 = MCU_PA4 / DAC_OUT1，以及 TP1 在哪
- [ ] `.ioc` 已开 DAC OUT1、DMA2_Channel3、TIM7(TRGO=Update)
- [ ] 生成代码中 `HAL_DAC_MODULE_ENABLED` / `hal_dac.c` / `HAL_DAC_MspInit` 齐全
- [ ] PA4 = `GPIO_MODE_ANALOG`
- [ ] 波形表 `uint16_t`、12 位右对齐、DMA Circular 半字
- [ ] L1 静态三档电平实测通过
- [ ] L2 调试窗口能看到 `waveBuf` 与 DMA `CNDTR` 变化
- [ ] L3 TP1 上看到连续波形
- [ ] L4 改变 ARR/N 后频率按公式跟随
- [ ] 参数表已记录，ADC 留到下一轮

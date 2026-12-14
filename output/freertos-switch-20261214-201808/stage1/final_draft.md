# FreeRTOS 任务切换详解：从一次 1 ms 中断看懂 TCB、任务栈、PendSV 与 MSP/PSP

## 写在前面

这份文档写给刚学完"创建任务、vTaskDelay"、但对"切换到底怎么发生"还一头雾水的自学者。全文以 STM32F103RCT6（Cortex-M3 内核，无 FPU）上的 FreeRTOS V10 移植层（port.c，ARM_CM3）为例，所有寄存器、地址都是示例值，方便你把抽象的流程对上号。

读完你应该能回答三个问题：切换的时候 CPU 把什么存到了哪里；SysTick 和 PendSV 为什么分工；MSP 和 PSP 为什么必须是两根栈。

## 一、先看一个真实场景：第 1.000 毫秒发生了什么

假设示波器工程里现在有两个任务：

| 任务 | 优先级 | 在干什么 | 栈大小 |
| --- | --- | --- | --- |
| Task_Sample | 3（较高） | 每 1 ms 醒来采一次 ADC，采完调用 vTaskDelay(1) 睡下 | 100 字（400 字节） |
| Task_Display | 2（较低） | 不停刷新屏幕，几乎从不阻塞 | 200 字（800 字节） |

时刻 t = 0 ms：两个任务都就绪，调度器挑优先级高的 Task_Sample。它采完一次 ADC，调用 vTaskDelay(1)，自己排进延时列表，触发一次切换，于是轮到 Task_Display。

Task_Display 进入自己的主循环，假设它此刻正跑到刷新函数里的某一句，CPU 里的现场是：

| 寄存器 | 示例值 | 含义 |
| --- | --- | --- |
| PC | 0x08004A2C | 下一条要执行的指令 |
| LR | 0x08004A11 | 函数返回地址 |
| R0 / R1 / R2 / R3 | 0x20000A10 / 3 / 0 / 0 | 正在用的参数和临时值 |
| R4 ~ R7 | 若干 | 循环变量、指针 |
| R8 ~ R11 | 若干 | 编译器分配的其他值 |
| xPSR | 0x61000000 | 标志位、当前指令地址等 |

时刻 t = 1.000 ms：SysTick 到点，中断来了。接下来按顺序发生六件事：

第一件，硬件自动把 8 个寄存器压进"当前任务"的栈。此刻当前任务是 Task_Display，所以这 8 个字压进的是 Task_Display 的栈（硬件靠 PSP 找到它）。压完以后，PSP 自动向下挪了 32 字节。

第二件，CPU 跳进 SysTick_Handler。从中断入口开始，CPU 改用 MSP 这根栈（硬件规定，异常处理一定用 MSP）。

第三件，SysTick_Handler 调用 xTaskIncrementTick()。系统节拍加 1，检查延时列表，发现 Task_Sample 的 1 ms 到了，把它挪回就绪列表。它的优先级 3 比当前任务的 2 高，于是函数告诉上层"需要切换"。

第四件，SysTick 并不当场切换，只是往中断控制寄存器 ICSR 的 PENDSVSET 位写 1，意思是"PendSV 在排队了"。

第五件，SysTick 退出时，硬件发现还有一个 PendSV 正等着，于是走"尾链"：不把刚才那 8 个寄存器弹回去，直接进 PendSV，省掉一次白弹白压。

第六件，PendSV 干活：把 Task_Display 的 R4~R11 也压进它的栈，把现在的栈顶记到它的 TCB 里；然后把当前任务换成 Task_Sample，从 Task_Sample 的 TCB 取出它的栈顶，弹出它的 R4~R11，把 PSP 指过去；异常返回，硬件从 Task_Sample 的栈里弹出那 8 个寄存器，CPU 回到 Task_Sample 上次停下的地方继续跑。

从此 CPU 就在跑 Task_Sample 了。等它下次调用 vTaskDelay(1)，再反向切回 Task_Display。全过程里 MSP 一次都没挪过窝。

## 二、六个零件，各管一摊

| 名词 | 用大白话说 | 代码或硬件里的样子 |
| --- | --- | --- |
| 寄存器 | CPU 手头正在用的值 | R0~R12、LR、PC、xPSR 等 |
| 任务栈 | 每个任务自己的一摞草稿纸，只从一头进出 | 一块内存，StackType_t 数组 |
| TCB | 任务档案卡，记着"草稿纸用到第几页" | 结构体 tskTaskControlBlock |
| SysTick | 每 1 ms 响一次的秒表 | 内核定时器中断 |
| PendSV | 真正动手换人的那个中断 | 一个可挂起的系统异常 |
| MSP / PSP | 两根栈指针：公家的和各自用的 | Cortex-M 的两个栈指针寄存器 |

把这六个词放进同一句话：SysTick 到点喊"看看该不该换人"，调度器说"该换"，于是挂起 PendSV；PendSV 把当前任务的寄存器压进它自己的栈，把栈顶记进它的 TCB，再从下一个任务的 TCB 找到它的栈顶、把寄存器弹出来，完成换人。

## 三、任务栈：一摞只能从顶上拿的纸

栈的生长方向是"从高地址往低地址长"。压栈就是栈顶往下挪一格、把值放进去；出栈就是把值取走、栈顶往上挪回来。在 Cortex-M3 上这是硬件支持的"满递减栈"。

一次切换会在被切走的任务栈上留下 16 个字，共 64 字节：

| 位置（从高地址到低地址） | 内容 | 谁压的 |
| --- | --- | --- |
| 最高 | xPSR | 硬件自动 |
| | PC | 硬件自动 |
| | LR | 硬件自动 |
| | R12 | 硬件自动 |
| | R3 | 硬件自动 |
| | R2 | 硬件自动 |
| | R1 | 硬件自动 |
| | R0 | 硬件自动 |
| | R4 | PendSV 手动 |
| | R5 | PendSV 手动 |
| | R6 | PendSV 手动 |
| | R7 | PendSV 手动 |
| | R8 | PendSV 手动 |
| | R9 | PendSV 手动 |
| | R10 | PendSV 手动 |
| 最低（栈顶指针指向这里） | R11 | PendSV 手动 |

套进具体地址看一眼更踏实。假设 Task_Display 的 1 KB 栈占据 0x20001000 到 0x200013FF，栈底在高地址那头。它运行到一半时 PSP 大致在 0x200013A8（说明已经用了 0x58 字节）。SysTick 进来，硬件压 8 个字，PSP 减 32 字节到 0x20001388；PendSV 再压 R4~R11 共 8 个字，PSP 到 0x20001368，这个数被写进 TCB_Display 的 pxTopOfStack。等下次恢复它：从 0x20001368 弹出 8 个字，PSP 回到 0x20001388；异常返回时硬件再弹 8 个字，PSP 回到 0x200013A8，和被打断前一个字节都不差。

栈里除了这 16 个字，平时还放着函数调用的返回地址、局部变量、传参用的临时空间。任务还没被切换过时，栈里放的是函数自己的东西；被切走过一次之后，最上面就多出这 16 个字的"现场"。

有一个很常见的坑：xTaskCreate 里的栈深参数 usStackDepth，单位是"字"不是"字节"。STM32F103 上一个字 4 字节，填 100 实际分配 400 字节，不是 100 字节。填错了要么浪费一大块堆，要么栈不够用直接 HardFault。

栈到底够不够用，可以用 uxTaskGetStackHighWaterMark(NULL) 查：它返回这个任务历史上栈剩余空间的最小值（单位同样是字）。返回值接近 0 就说明快踩到底了。打开 configCHECK_FOR_STACK_OVERFLOW 并实现溢出钩子函数 vApplicationStackOverflowHook，可以在溢出时立刻抓到，比事后对着 HardFault 抓瞎强得多。

## 四、TCB：一张写着"我在哪"的工牌

TCB 是 FreeRTOS 给每个任务建的结构体，动态创建任务时和一个栈块一起从堆上分配出来。最关键的几个字段：

| 字段 | 记着什么 | 切换时用到吗 |
| --- | --- | --- |
| pxTopOfStack | 这个任务栈当前的栈顶 | 用，切换的核心就是保存和恢复它 |
| xStateListItem | 这个任务挂在就绪列表、延时列表还是挂起列表 | 用，调度器靠它找任务 |
| xEventListItem | 这个任务在等哪个事件（信号量、队列、通知） | 等事件时用 |
| uxPriority | 优先级 | 用，挑下一个任务时比较 |
| pxStack | 栈块的起始地址，栈溢出检查用 | 不用 |
| pcTaskName | 任务名字，调试打印用 | 不用 |
| uxTCBNumber 等 | 调试跟踪用 | 不用 |

要特别记一点：pxTopOfStack 是结构体的第一个成员。这不是巧合，是为了汇编方便。汇编里只要知道 TCB 的地址，用偏移 0 就能取到栈顶，不用管后面字段怎么排布，所以 port.c 里才有那句简简单单的 ldr r0, [r2]。

还要理解另一层：调度器从头到尾只认识 TCB，不认识任务函数。任务函数的地址只在第一次启动时用一次——它被塞进伪造的栈帧里，等第一次"出栈"时由硬件当作返回地址弹进 PC，任务才算正式开跑。

## 五、压栈时那 16 个字，为什么分两批

Cortex-M3 的异常入口只自动保存 8 个寄存器：R0~R3、R12、LR、PC、xPSR。剩下的 R4~R11 是 FreeRTOS 在 PendSV 里手动压的。

原因在 ARM 的过程调用标准（AAPCS）：它把寄存器分成两类。

| 类别 | 包括 | 规则 |
| --- | --- | --- |
| 调用者保存 | R0~R3、R12、LR | 被调用的函数可以随便改，调用者自己负责备份 |
| 被调用者保存 | R4~R11 | 被调用的函数如果想用，必须自己先存好、返回前恢复 |

硬件把异常处理看成一次"函数调用"，于是按规矩只自动保存调用者保存的那批；R4~R11 属于"被调用者保存"，理应由异常处理程序自己保护。在任务切换里，这个"异常处理程序"就是 PendSV，所以由它手动压、手动弹。

如果芯片带 FPU（比如 STM32F4 的 Cortex-M4F），且任务用了浮点运算，那么切换时还多出 S0~S15 和 FPSCR 这十几个寄存器，FreeRTOS 会走带 FPU 的移植版本 port.c，用惰性压栈处理。STM32F103 没有 FPU，这一块可以直接跳过。

## 六、SysTick 与 PendSV：一个喊话的，一个动手的

这两个中断经常被混在一起问，分工其实很清楚。

SysTick 是节拍源，一秒响一千次。它在中断里做两件事：给系统节拍加 1，把到期的延时任务挪回就绪列表；如果发现现在该换任务了，就挂起 PendSV。它自己绝不切换。

主动让路的情况也一样。任务调用 vTaskDelay、vTaskNotifyGive、taskYIELD，或者中断里释放了一个信号量唤醒了更高优先级的任务，最终都是往 ICSR 的 PENDSVSET 位写 1，挂起 PendSV，然后老老实实返回。

为什么不直接切，非要转一道手？关键在于 PendSV 被配置成了整个系统里最低优先级的中断（STM32F103 上优先级只有 4 位，也就是 15 这一档）。最低意味着：只要还有任何中断在跑，它就得等着。于是切换永远发生在所有中断都处理完、即将回到任务上下文的那个干净的边界上。

如果反过来，在某个中断里直接做切换，会有两个麻烦。一是中断嵌套是后进先出的，切换做到一半被更高优先级的中断打断，此时 PSP 可能指着旧任务的栈，或者指着新任务的半截栈，再来一次压栈就乱套了。二是中断里压的栈属于被中断的任务，但那时候到底该算哪个任务都说不清。把切换单独交给一个最低优先级、只在所有中断之后执行的异常，逻辑就干净了。

顺带解释前面出现的"尾链"：SysTick 退出时发现 PendSV 排着队，硬件就不弹出刚才压的 8 个寄存器，直接进入 PendSV。因为马上要进另一个异常，弹了还得再压，纯属浪费，硬件帮系统省掉了这次往返。

## 七、PendSV 里到底干了什么：五步加一份简化汇编

下面是 Cortex-M3 移植层里 xPortPendSVHandler 的简化版，去掉了 FPU 和 r14 的相关细节，保留主干。

```c
/* 文件：port.c（Cortex-M3 移植层），注释为本文所加 */
__asm void xPortPendSVHandler(void)
{
    extern pxCurrentTCB;
    mrs   r0, psp                /* r0 = 当前任务的 PSP，也就是栈顶 */
    ldr   r1, =pxCurrentTCB      /* r1 = 全局指针 pxCurrentTCB 的地址 */
    ldr   r2, [r1]               /* r2 = 当前任务的 TCB 地址 */
    stmdb r0!, {r4-r11}          /* 手动把 R4~R11 压进当前任务栈 */
    str   r0, [r2]               /* TCB->pxTopOfStack = 新的栈顶 */
    bl    vTaskSwitchContext     /* 挑下一个任务，改掉 pxCurrentTCB */
    ldr   r1, =pxCurrentTCB
    ldr   r2, [r1]               /* r2 = 新任务的 TCB */
    ldr   r0, [r2]               /* r0 = 新任务的栈顶 */
    ldmia r0!, {r4-r11}          /* 弹出新任务的 R4~R11 */
    msr   psp, r0                /* PSP 改指新任务的栈 */
    orr   lr, lr, #0x04          /* 让异常返回后使用 PSP */
    bx    lr                     /* 异常返回，硬件弹剩下 8 个寄存器 */
}
```

对应成中文就是五步。

第一步，硬件在进来之前已经把当前任务的 8 个寄存器压好了（或者尾链进来时本来就压好了），PSP 指着那份现场。

第二步，压 R4~R11。汇编里 stmdb 是"先减地址再存多个"，r0 里的 PSP 一路向下挪，挪完后 r0 就是新的栈顶。紧接着 str r0, [r2] 把新栈顶写进当前任务 TCB 的 pxTopOfStack。到这儿，被切走任务的现场就完整封存了，等于在书里夹了个书签。

第三步，调用 vTaskSwitchContext。它从就绪列表里找出优先级最高的任务，把全局指针 pxCurrentTCB 指过去；同优先级之间按时间片轮转。它只换指针，不动任何寄存器现场。

第四步，照着新任务 TCB 的 pxTopOfStack 把 r0 取出来，ldmia 把新任务上次存的 R4~R11 弹回寄存器，msr psp, r0 把 PSP 挪到新任务的栈上。

第五步，orr lr, lr, #0x04 把 EXC_RETURN 的位 2 置上，表示"返回后回到线程模式并用 PSP"，然后 bx lr 触发异常返回。硬件自动从新任务的栈里弹出 xPSR、PC、LR、R12、R3~R0，PC 一变，CPU 就接着新任务上次停下的那条指令跑。

## 八、MSP 和 PSP：公家的桌子与各自的桌子

Cortex-M3 有两条栈指针。复位后默认只有 MSP 在干活，任务调度器一启动，PSP 才被用起来。

| 项目 | MSP 主栈 | PSP 进程栈 |
| --- | --- | --- |
| 谁在用 | 中断、异常处理程序 | 任务代码 |
| 有几根 | 全局一根 | 每个任务一根自己的栈，PSP 指针指向当前任务那根 |
| 地址从哪来 | 向量表第一个字，STM32 启动文件里的 Stack_Size | 每个任务创建时从堆上分配 |
| 切换任务时 | 一动不动 | 换指向 |

任务代码什么时候从 MSP 换到 PSP？在启动第一个任务的时候，vPortSVCHandler 会把 CONTROL 寄存器的位 1（SPSEL）置 1，从此线程模式就用 PSP 了。而一旦进入中断或异常，硬件强制切回 MSP，没得商量。

这样分开的好处有两个。一是隔离：中断现场存在 MSP 上，哪怕某个任务栈写到溢出，也不会直接冲掉中断现场；反过来中断嵌套再深，也不会去挤占任务那点栈空间。二是清晰：切换任务只要改 PSP 的指向，MSP 整场不动。

顺带一个实战经验。STM32F103 的启动文件里 Stack_Size EQU 0x400，那 1 KB 是给 MSP 的。如果中断回调里放了很大的局部数组，或者中断嵌套很深，MSP 会吃紧，表现出来往往就是莫名其妙的 HardFault。遇到"任务栈明明够，却还是挂了"的情况，记得把 MSP 也该算进预算里。

## 九、第一次启动：先伪造一套假现场

PendSV 每次恢复任务，都假设任务栈里整整齐齐躺着一套 16 字的现场。可第一个任务还没跑过，哪来的现场？答案是：创建任务时提前伪造好一份。

xTaskCreate 里会调用 pxPortInitialiseStack，往新栈里从高到低填上这么几样：

| 位置 | 填入的值 | 用意 |
| --- | --- | --- |
| xPSR | 0x01000000 | 最低位 Thumb 状态置 1，否则跳过去就 HardFault |
| PC | 任务函数的入口地址 | 第一次出栈时硬件从这里开始执行 |
| LR | prvTaskExitError | 任务函数万一 return，就掉进这个报错函数 |
| R12、R3、R2、R1 | 0 | 首次运行不需要初值 |
| R0 | 任务参数 pvParameters | 任务函数一进来就能拿到参数 |
| R4~R11 | 0 | 同上 |

填完后，返回的指针指向 R4 那一格，作为这个任务的初始 pxTopOfStack。之后的一切，就和普通切换一模一样了；vStartFirstTask 触发一次 SVC，vPortSVCHandler 取出这个栈顶、弹出 R4~R11、把 PSP 指过去并把 CONTROL 设为 2，最后 bx lr 异常返回，硬件弹出 8 个寄存器，PC 指向任务入口，任务就这样"凭空"开跑了。

这也解释了为什么任务函数不能 return：它的返回地址被故意设成了 prvTaskExitError，真返回了就会进断言或者报错，那是 FreeRTOS 在提醒你"任务不该结束"。

## 十、整条链路一张表

| 时刻 | 发生什么 | 谁在用栈 | 谁被改了 |
| --- | --- | --- | --- |
| t = 0 ms | Task_Sample 采完一次，调用 vTaskDelay(1) | PSP（任务栈） | 自己排进延时列表，挂起 PendSV |
| t = 0 ms | PendSV 运行，切到 Task_Display | PSP 换到 Display 的栈 | pxCurrentTCB 指向 Display |
| t = 1.000 ms | SysTick 中断进入，硬件压 8 个寄存器 | 入口时用 PSP，处理器转入 MSP | Display 栈顶减 32 字节 |
| t = 1.000 ms | xTaskIncrementTick 把 Sample 挪回就绪列表 | MSP | 发现优先级更高，挂起 PendSV |
| t = 1.000 ms | SysTick 退出，尾链进 PendSV | MSP，PSP 仍指 Display 栈 | 压 R4~R11 并记进 TCB_Display |
| t = 1.000 ms | PendSV 调 vTaskSwitchContext | MSP | pxCurrentTCB 改指 Sample |
| t = 1.000 ms | PendSV 恢复 Sample 的 R4~R11，改 PSP | PSP 换到 Sample 的栈 | 异常返回，硬件弹 8 个并跳回 Sample |

## 十一、五个容易搞混的地方

第一，以为切换要保存所有寄存器。其实 Cortex-M3 上固定是 16 个字：硬件 8 个加手动 8 个。带 FPU 的芯片且任务用了浮点，才会额外保存 S0~S15 等。

第二，以为 SysTick 里直接换任务。SysTick 只负责判断和挂起 PendSV，真正动手的是 PendSV。

第三，以为每个任务都有自己的 MSP。MSP 全局只有一根，归中断用；任务用的是 PSP，只是每个任务背后的那块栈内存是各自分配的。

第四，以为栈大小填的是字节数。usStackDepth 的单位是字，32 位机上一个字 4 字节，填 100 就是 400 字节。

第五，以为 PendSV 是 FreeRTOS 造出来的。它是 ARM 架构里本来就有的系统异常，设计时就是留给操作系统做上下文切换用的，FreeRTOS 只是拿来用。

## 十二、面试被问到可以这么答

问：为什么用 PendSV 切换，而不在 SysTick 里直接切？答：SysTick 里还处于中断上下文，直接切会把中断嵌套和任务栈搅在一起；PendSV 被设成最低优先级，能保证在全部中断退出后再执行。而且主动让路、中断唤醒高优先级任务这些场景也都能统一走 PendSV，一个出口。

问：为什么 R4~R11 要手动保存在 PendSV 里？答：硬件入口按 AAPCS 只自动保存调用者保存的 R0~R3、R12、LR、PC、xPSR 共 8 个，R4~R11 属于被调用者保存，需要异常处理程序自己负责，所以 PendSV 手动压栈和出栈。

问：MSP 和 PSP 为什么要分开？答：把中断现场和任务现场隔离，既防止任务栈溢出破坏中断栈，也避免中断嵌套占用任务栈；切换任务只需要改 PSP，MSP 始终不动。

问：TCB 的第一个成员为什么是 pxTopOfStack？答：汇编里访问结构体成员要靠偏移量，放在第一个，偏移就是 0，取栈顶只要一条 ldr，也不用关心 TCB 其余字段怎么排。

问：一次上下文切换开销有多大？答：本质是 16 个字进出内存，再加上链表挑选任务。在 72 MHz 的 STM32F103 上通常在微秒量级，比一次 GPIO 翻转多不了多少，所以 FreeRTOS 可以做到 1 ms 甚至更短的节拍而开销可接受。

## 十三、对照源码看哪里

| 名称 | 位置 | 对应本文哪一段 |
| --- | --- | --- |
| pxPortInitialiseStack | port.c | 第九节，伪造初始栈帧 |
| vPortSVCHandler | port.c | 第九节，启动第一个任务 |
| xPortPendSVHandler | port.c | 第七节，五步切换 |
| xPortSysTickHandler | port.c | 第六节，节拍中断入口 |
| vTaskSwitchContext | tasks.c | 第七节第三步，挑下一个任务 |
| pxCurrentTCB | tasks.c | 全局变量，指向当前任务 TCB |
| xTaskIncrementTick | tasks.c | 第六节，处理节拍与延时列表 |
| portYIELD / portYIELD_WITHIN_API | portmacro.h、port.c | 第六节，挂起 PendSV |

看源码时建议先盯住 pxCurrentTCB 这一个全局变量：它在哪被读、在哪被改，切换的主线就出来了。

## 十四、想真正弄懂，做三个小实验

实验一，盯住一个变量。在调试器里给 xPortPendSVHandler 下断点，每次命中时看三个值：PSP 寄存器的值、pxCurrentTCB 指向谁、那个 TCB 里的 pxTopOfStack 是多少。单步走一遍，看 PSP 和 pxTopOfStack 怎么一增一减地变化，比读十遍文字都管用。

实验二，故意把栈压爆。把某个任务的栈深从 200 改成 24，打开 configCHECK_FOR_STACK_OVERFLOW 并实现 vApplicationStackOverflowHook，观察它在哪个点触发。你会直观感受到"栈涨到某个地址就撞墙"是什么意思。

实验三，量一量余量。在任务循环里定期打印 uxTaskGetStackHighWaterMark(NULL)，改大局部数组或者加深函数调用，看这个数怎么往下掉。以后给任务定栈大小时心里就有谱了，不会只凭感觉填 128 字碰运气。

## 十五、一页速记

一句话：任务切换就是把当前任务的 16 个字寄存器压进它自己的栈，记下栈顶，再捞出下一个任务的栈顶，把那 16 个字弹回来。

五步口诀：SysTick 到点判一判，挂起 PendSV 排后边；PendSV 压好 R4 到 R11，栈顶写进 TCB 里；挑出下一个最高优，取出栈顶往外弹；PSP 一指换天下，异常返回接着干。

三条铁律：任务用 PSP，中断用 MSP；硬件存 8 个，软件存 8 个；切换只在中断都退干净之后发生。

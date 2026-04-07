# Shellcode 链接编译说明

## 问题背景

编译器编译多个 `.c` 文件时，每个函数都会被放入 `.text` 段。但问题是：**编译器和链接器不保证函数在最终二进制中的排列顺序**。

对于 shellcode 来说，`_start` **必须出现在二进制文件的第 0 字节**，因为加载器会直接跳转到 shellcode 的起始地址执行。如果 `_start` 被链接到了中间位置，程序就会从别的函数开始执行，直接崩溃。

## `section(".text._start")` 做了什么

它把 `_start` 函数放到一个**自定义的段** `.text._start` 中，而不是默认的 `.text` 段。

```c
void __attribute__((naked, noreturn, section(".text._start"))) _start(void) { ... }
```

- `naked`: 编译器不生成函数序言/尾声代码，函数体完全由内联汇编控制
- `noreturn`: 告诉编译器函数永远不会返回（最后调了 `sys_exit`）
- `section(".text._start")`: 将函数放入名为 `.text._start` 的段中

## 链接脚本如何配合

在链接脚本 `shellcode.ld` 中，按**书写顺序**合并各个输入段到输出的 `.text` 段：

```ld
.text : {
    *(.text._start)     /* ① 确保_start函数在最前面 */
    *(.text)            /* ② 其他普通函数代码 */
    *(.text.*)          /* ③ 所有其他代码子段 */
}
```

链接器按照这个顺序依次放置：

1. **第一个放入** `*(.text._start)` → `_start` 函数
2. 然后放入 `*(.text)` → 其他普通函数
3. 最后放入 `*(.text.*)` → 其他自定义子段

## 工作流程

```
编译阶段（各 .c 文件）：
  _start()        → 放入 .text._start 段
  shellcode_main() → 放入 .text 段
  其他函数()       → 放入 .text.xxx 段

链接阶段（链接脚本控制合并顺序）：
  ① *(.text._start)  → 偏移 0x0
  ② *(.text)          → 紧随其后
  ③ *(.text.*)        → 最后

最终 shellcode 二进制：
  0x00: _start 代码
  0x1C: shellcode_main 代码
  0xXX: 其他函数代码
```

## 实际效果验证

从项目编译出的反汇编可以看到效果 — `_start` 确实在地址 `0x400000`（最开头）：

```asm
0000000000400000 <.text>:
  400000: mov   x0, sp                    ← _start 在最前面！
  400004: and   x0, x0, #0xfffffffffffffff0
  400008: mov   sp, x0
  40000c: bl    0x40001c                   ← shellcode_main 排在后面
```

## 链接脚本其他关键部分

### 入口点声明

```ld
ENTRY(_start)
```

告诉链接器程序入口是 `_start` 符号。

### 起始地址

```ld
. = 0x0;
```

将代码段起始地址设为 0（shellcode 是位置无关代码，不依赖固定地址）。

### 丢弃不需要的段

```ld
/DISCARD/ : {
    *(.note.*)
    *(.comment)
    *(.eh_frame)
    ...
}
```

丢弃调试信息、注释、异常处理帧等不需要的段，使最终 shellcode 二进制尽可能小。

### 关键编译选项

| 选项 | 作用 |
|------|------|
| `-fPIC` | 生成位置无关代码 |
| `-fno-stack-protector` | 关闭栈保护（shellcode 中无法使用） |
| `-nostdlib` | 不链接标准库 |
| `-nostartfiles` | 不使用系统默认启动文件（我们自己提供 `_start`） |
| `-static` | 静态链接 |
| `-Os` | 优化代码大小 |
| `-Wl,-T,shellcode.ld` | 指定使用自定义链接脚本 |
| `-Wl,--gc-sections` | 删除未使用的段 |
| `-Wl,--strip-all` | 去除所有符号信息 |
| `-Wl,--build-id=none` | 不生成 build-id 段 |

```flowchart


flowchart LR
subgraph 编译阶段["编译阶段 (各 .c 文件)"]
A["_start()<br/>→ .text._start 段"]
B["shellcode_main()<br/>→ .text 段"]
C["其他函数()<br/>→ .text.xxx 段"]
end

    subgraph 链接阶段["链接脚本控制合并顺序"]
        D["① *(.text._start)<br/>偏移 0x0"]
        E["② *(.text)<br/>紧随其后"]
        F["③ *(.text.*)<br/>最后"]
    end

    subgraph 最终二进制["最终 shellcode 二进制"]
        G["0x00: _start 代码<br/>0x1C: shellcode_main 代码<br/>0xXX: 其他函数代码"]
    end

    A --> D
    B --> E
    C --> F
    D --> G
    E --> G
    F --> G


```
## 总结

| 组件 | 作用 |
|------|------|
| `section(".text._start")` | 把 `_start` 放入独立的 `.text._start` 段，与其他函数的 `.text` 段分开 |
| 链接脚本 `*(.text._start)` 写在第一行 | 链接时优先放置这个段，保证 `_start` 位于二进制最前面（偏移 0） |
| 两者配合 | 无论项目有多少个 `.c` 文件、多少个函数，`_start` 永远是 shellcode 的第一条指令 |

如果不用 `section` 属性，`_start` 可能被链接器随机放到中间某处，shellcode 加载后跳转到起始地址就不是 `_start`，程序会直接崩溃。


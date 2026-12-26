# lean-c23 中文手册术语表（TERMS）

本文件是 `doc/zh_CN/` 中文版手册的**统一术语表**：列出英文手册（`doc/*.texi`）中需要统一译法的术语、本手册采用的中文译法、译法出处，以及必须保留英文的情形。后续各章翻译与交叉核对以本表为准；本文件是纯 Markdown 参考文档，**不参与 `makeinfo` 构建**。

## 0. 使用规则

### 0.1 一律保留英文、不翻译的内容

| 类别 | 例子 | 处理方式 |
| --- | --- | --- |
| 命令行选项 | `-Wall`、`-O2`、`-std=c11`、`-g`、`-fPIC`、`-Werror`、`-pedantic` | 原样保留；首次出现可加中文说明，如"`-Wall`（启用常用警告）" |
| 选项实参取值 | `c11`、`c17`、`c23`、`gnu23`、`iso9899:2011` | 原样保留，不翻译 |
| 代码、宏名、函数名、类型名 | `pthread_create`、`__STDC_VERSION__`、`size_t`、`NULL`、`stdatomic.h` | 一律不翻译，正文用代码字体 |
| 命令与文件名 | `c23cc`、`c23ar`、`ar`、`as`、`ld`、`crt1.o`、`libc.a` | 一律不翻译 |
| ELF/DWARF 专有名 | `R_X86_64_64`、`.debug_line`、`DW_TAG_compile_unit`、`PT_TLS` | 原样保留 |
| 汇编指令与寄存器 | `.section`、`.globl`、`.loc`、`%rax`、`%xmm0` | 原样保留 |
| 标准关键字与标识符 | `_Atomic`、`_Thread_local`、`constexpr`、`nullptr`、`typeof` | 原样保留，可在括号中给出中文释义 |

规则：**凡是可以原样出现在源代码、命令行或链接器脚本里的拼写，一律不翻译**。正文首次出现时采用"英文（中文说明）"的形式，其后直接使用英文。

### 0.2 译法选择原则

- 以 ISO C 标准术语的通行中文译法（GB 系列译名与主流中文 C 语言文献）和 GCC 中文文档社区的惯例为准；
- **一词一译**：同一英文术语全手册只用一个中文译法；表中"说明"列给出的备选译法仅用于识别旧译法，不用于正文；
- 中文手册中术语首次出现时写"中文译法（英文）"，其后可只用中文；
- 缩写（ABI、ELF、DWARF、TLS、TCB、UB 等）保留英文，首次出现时给出中文全称；
- 括注英文时使用半角括号并在括号内保留原词，便于与英文手册交叉核对。

### 0.3 表格列说明

各节表格的列依次为：**英文**（原术语）、**中文译法**（本手册采用的译法）、**出处**（标准条款号或资料惯例）、**说明**（译法要点、何时保留英文）。出处中"ISO C §x.y.z"指 ISO/IEC 9899（C11/C17 编号，C23 未重排的沿用），"GCC"指 GCC 中文文档社区惯例，"GAS/binutils"指汇编器与二进制工具文档惯例，"ELF/DWARF"指对应规范惯例，"psABI"指 System V AMD64 处理器补充规范。

## 1. 标准与行为

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| ISO C standard | ISO C 标准 | ISO/IEC 9899 | 指国际 C 语言标准整体 |
| C23 / C11 / C17 | C23、C11、C17（保留） | ISO/IEC 9899:2024 等 | 标准版本名不翻译 |
| conformance | 一致性 | ISO C §4 | conforming program 一致程序 |
| strictly conforming | 严格一致 | ISO C §4 | |
| hosted implementation | 宿主实现 | ISO C §4 | `__STDC_HOSTED__` 为 1 |
| freestanding implementation | 独立实现 | ISO C §4 | 亦译"自由环境"，本手册统一用"独立" |
| implementation | 实现 | 通用 | 指编译器与库的整体 |
| behavior | 行为 | ISO C §3.4 | |
| implementation-defined behavior | 实现定义行为 | ISO C §3.4.1 | 必须由实现文档化；本手册"C 实现定义行为"各章逐项说明 |
| undefined behavior | 未定义行为 | ISO C §3.4.3 | 缩写 UB 可保留；对 UB 无任何要求 |
| unspecified behavior | 未指定行为 | ISO C §3.4.4 | 亦见"未指明行为"，本手册统一用"未指定" |
| locale-specific behavior | 区域设置相关行为 | ISO C §3.4.2 | |
| constraint | 约束 | ISO C §3.8 | 与内联汇编的"操作数约束"同词，按上下文区分 |
| constraint violation | 违反约束 | ISO C §5.1.1.3 | 须产生诊断 |
| diagnostic | 诊断 | ISO C §5.1.1.3 | |
| runtime constraint | 运行时约束 | ISO C 附录 K | 边界检查接口的约束 |
| implementation limit | 实现限制 | ISO C §5.2.4.1 | minimum maximum 译"最小上限" |
| translation unit | 翻译单元 | ISO C §6.9 | 一个源文件经预处理后的整体 |
| translation phase | 翻译阶段 | ISO C §5.1.1.2 | 共 8 个阶段 |
| translation environment | 翻译环境 | ISO C §5.1.1 | |
| execution environment | 执行环境 | ISO C §5.1.2 | |
| multi-threaded execution | 多线程执行 | ISO C §5.1.2.4 | C11 引入 |
| forward reference | 前向引用 | ISO C 通用 | |
| undefined reference | 未定义引用 | GNU ld 惯例 | 链接期错误，见第 5 节 |
| feature test macro | 特性测试宏 | 通用惯例 | 如 `__STDC_NO_ATOMICS__` |
| version-test macro | 版本测试宏 | 通用惯例 | 如 `__STDC_VERSION__` |
| known limitation | 已知限制 | 本手册 | 实现的偏差与限制，手册中逐项列出 |
| documented deviation | 有文档的偏差 | 本手册 | 手册明确承认的与标准的偏离 |

## 2. 词法元素

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| lexical element | 词法元素 | ISO C §6.4 | |
| token | 记号 | ISO C §6.4 | 亦见"标记/单词"，本手册统一用"记号" |
| preprocessing token | 预处理记号 | ISO §6.4 | 翻译阶段 3 的产物 |
| keyword | 关键字 | ISO §6.4.1 | |
| identifier | 标识符 | ISO §6.4.2 | |
| reserved identifier | 保留标识符 | ISO §7.1.3 | 下划线开头的保留名 |
| universal character name | 通用字符名 | ISO §6.4.3 | `\u`/`\U` 形式 |
| character constant | 字符常量 | ISO §6.4.4.4 | |
| escape sequence | 转义序列 | ISO §6.4.4.4 | |
| simple escape sequence | 简单转义序列 | ISO | 如 `\n` |
| string literal | 字符串字面量 | ISO §6.4.5 | 亦见"字符串常量"，本手册统一用"字面量" |
| integer literal suffix | 整数字面量后缀 | — | `wb` 后缀为 C23 新增，后缀本身保留 |
| punctuation | 标点符号 | ISO §6.4.6 | punctuator 亦译"标点符" |
| header name | 头文件名 | ISO §6.4.7 | |
| preprocessing number | 预处理数 | ISO §6.4.8 | 不是"数字常量"，注意与浮点常量区分 |
| comment | 注释 | 通用 | |
| white space | 空白 | ISO | |
| digraph | 二合字符 | ISO §6.4.6 | 亦见"双字符组" |
| trigraph | 三合字符 | ISO（C23 删除） | |
| line splicing | 行拼接 | ISO 阶段 2 | 反斜杠-换行 |
| execution character set | 执行字符集 | ISO §5.1.1.2 | |
| basic execution character set | 基本执行字符集 | ISO | |
| null character | 空字符 | ISO | `\0` |
| newline | 换行 | 通用 | |

## 3. 声明、类型与对象

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| declaration | 声明 | ISO §6.7 | |
| definition | 定义 | ISO §6.7 | |
| declarator | 声明符 | ISO | |
| type specifier | 类型说明符 | ISO §6.7.2 | |
| type qualifier | 类型限定符 | ISO §6.7.3 | const/volatile/restrict/_Atomic |
| function specifier | 函数说明符 | ISO §6.7.4 | `inline`、`_Noreturn` |
| storage-class specifier | 存储类说明符 | ISO §6.7.1 | |
| alignment specifier | 对齐说明符 | ISO（C11） | `_Alignas` |
| attribute specifier | 属性说明符 | ISO（C23） | `[[...]]`，属性名保留英文 |
| initializer | 初始化器 | ISO | 亦见"初始化式" |
| designated initializer | 指定初始化器 | ISO | |
| empty initializer | 空初始化器 | C23 | `{}` |
| compound literal | 复合字面量 | ISO §6.5.2.5 | 亦见"复合文字" |
| typedef name | typedef 名 | ISO §6.7.7 | `typedef` 保留 |
| object | 对象 | ISO §3.15 | |
| type | 类型 | ISO §6.2.5 | |
| object type | 对象类型 | ISO | |
| function type | 函数类型 | ISO | |
| incomplete type | 不完整类型 | ISO | |
| complete type | 完整类型 | ISO | |
| compatible type | 兼容类型 | ISO §6.2.7 | |
| composite type | 复合类型 | ISO | |
| derived type | 派生类型 | ISO | |
| scalar type | 标量类型 | ISO | |
| aggregate type | 聚合类型 | ISO | |
| array type | 数组类型 | ISO | |
| pointer type | 指针类型 | ISO | |
| function designator | 函数指示符 | ISO §6.3.2.1 | |
| enumeration constant | 枚举常量 | ISO | |
| underlying type | 底层类型 | C23 | 枚举的底层类型 |
| fixed underlying type | 固定底层类型 | C23 | `enum E : T` |
| bit-field | 位域 | ISO | 亦见"位字段" |
| flexible array member | 柔性数组成员 | ISO §6.7.2.1 | |
| variable length array (VLA) | 变长数组 | ISO §6.7.6.2 | 亦译"可变长数组"，统一用"变长" |
| bit-precise integer type | 位精确整数类型 | C23 | `_BitInt(N)` |
| extended integer type | 扩展整数类型 | ISO | 实现自定义的整数类型 |
| integer conversion rank | 整数转换等级 | ISO §6.3.1.1 | 亦见"转换秩" |
| alignment | 对齐 | ISO §6.2.8 | |
| extended alignment | 扩展对齐 | ISO | 超过基本对齐的对齐 |
| over-alignment | 超对齐 | — | `max_align_t` 相关 |
| padding | 填充 | ISO | 结构体/联合的填充字节 |
| padding bits | 填充位 | ISO | 整数表示中的填充位 |
| trap representation | 陷阱表示 | ISO §6.2.6.1 | 亦译"陷入表示" |
| indeterminate value | 不确定值 | ISO | 未初始化对象的值 |
| memory location | 内存位置 | ISO §3.14 | 数据竞争的判定单位 |
| data race | 数据竞争 | ISO §5.1.2.4 | C11 引入 |
| object representation | 对象表示 | ISO §6.2.6.1 | |
| value representation | 值表示 | ISO | |
| two's complement | 二进制补码 | ISO | 本实现的有符号整数表示 |
| little-endian | 小端 | 通用 | 字节序 |
| byte order | 字节序 | 通用 | |
| attribute attachment | 属性附属（appertain） | ISO | 属性依附到哪个声明实体 |
| GNU spelling | GNU 拼写 | GCC | `__attribute__((...))` 形式 |
| C23 spelling | C23 拼写 | C23 | `[[...]]` 形式 |
| namespaced attribute | 带命名空间的属性 | C23 | 如 `[[gnu::unused]]` |
| maybe_unused | maybe_unused（保留） | C23 | 与 GNU `unused` 同义 |
| cleanup attribute | cleanup 属性 | GCC | 作用域退出时插入 `f(&obj)` 调用 |
| constructor/destructor attribute | constructor/destructor 属性 | GCC 惯例 | 地址放入 `.init_array`/`.fini_array` |
| symbol alias | 符号别名 | GCC | `alias` 属性，汇编输出用 `.set` 定义 |
| weak reference | 弱引用 | GNU ld 惯例 | 无定义的 weak 声明，缺席时地址为 0 |
| 位精确整数宽度宏 | BITINT_MAXWIDTH（保留） | C23 | 位精确整数类型的最大宽度宏 |

## 4. 作用域、链接与存储期

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| scope | 作用域 | ISO §6.2.1 | |
| block scope | 块作用域 | ISO | |
| file scope | 文件作用域 | ISO | |
| function scope | 函数作用域 | ISO | 仅标号 |
| function prototype scope | 函数原型作用域 | ISO | |
| identifier visibility | 标识符可见性 | 通用 | |
| name space | 名字空间 | ISO §6.2.3 | 标号、标签、成员等四类 |
| linkage | 链接 | ISO §6.2.2 | 亦译"连接属性"，统一用"链接" |
| external linkage | 外部链接 | ISO | |
| internal linkage | 内部链接 | ISO | |
| no linkage | 无链接 | ISO | |
| storage duration | 存储期 | ISO §6.2.4 | |
| automatic storage duration | 自动存储期 | ISO | |
| static storage duration | 静态存储期 | ISO | |
| allocated storage duration | 分配存储期 | ISO | |
| thread storage duration | 线程存储期 | ISO（C11） | `_Thread_local` |
| thread-local | 线程局部的 | ISO（C11） | 修饰对象时译"线程局部对象" |
| tentative definition | 暂定定义 | ISO §6.9.2 | |
| external definition | 外部定义 | ISO §6.9 | |
| block | 块 | ISO §6.8 | 复合语句 |
| automatic object | 自动对象 | ISO | |
| static object | 静态对象 | 通用 | |

## 5. 翻译与工具链

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| toolchain | 工具链 | 通用 | |
| compiler driver | 编译器驱动 | GCC 惯例 | `c23cc` 保留英文 |
| driver | 驱动 | GCC 惯例 | |
| preprocessor | 预处理器 | 通用 | |
| compiler proper | 编译器本体 | GCC 惯例 | |
| front end | 前端 | 通用 | |
| middle end | 中端 | GCC 惯例 | |
| back end | 后端 | 通用 | |
| lexer / tokenizer | 词法分析器 | 通用 | |
| parser | 解析器 | 通用 | 亦见"语法分析器" |
| semantic analysis | 语义分析 | 通用 | |
| type checker | 类型检查器 | 通用 | |
| intermediate representation (IR) | 中间表示 | 通用 | 缩写 IR 保留 |
| code generation | 代码生成 | 通用 | |
| instruction selection | 指令选择 | 通用 | |
| register allocation | 寄存器分配 | 通用 | |
| lowering | 降级 | 通用 | 从高级表示到低级表示的转换 |
| translation unit processing | 翻译单元处理 | ISO | |
| pipeline / pipeline stage | 流水线 / 流水线阶段 | 通用 | |
| pure function | 纯函数 | 通用 | 本实现各阶段均为纯函数 |
| hook | 钩子 | 通用 | 各阶段的扩展点（hooks） |
| proof obligation | 证明义务 | Lean/形式化惯例 | |
| translation validation | 翻译验证 | 形式化惯例 | IR 检查器逐次编译运行 |
| ratchet | 棘轮 | 项目惯例 | 回归测试棘轮：已通过的测试不得退化 |
| regression | 回归 | 通用 | |
| oracle compiler | 参照编译器 | 项目惯例 | runtime 上为 clang 15，验收用 gcc 13 |
| host compiler | 宿主编译器 | 项目惯例 | |
| host build | 宿主构建 | 项目惯例 | |
| cross-compilation | 交叉编译 | 通用 | 本工具链仅面向 x86-64 Linux |
| self-contained | 自包含 | 项目惯例 | 仅依赖 Linux 系统调用 |
| sysroot | 系统根（sysroot） | GCC 惯例 | 保留英文 |
| linker script | 链接器脚本 | GNU ld 惯例 | 本工具链不使用 |
| startup code | 启动代码 | 通用 | `crt1.o` 保留英文 |
| startup file | 启动文件 | 通用 | |
| object file | 目标文件 | 通用 | |
| relocatable object file | 可重定位目标文件 | ELF 惯例 | |
| executable file | 可执行文件 | 通用 | |
| shared library | 共享库 | 通用 | 可执行文件为静态链接；`-shared -fPIC` 可生成 `ET_DYN` 共享库 |
| static library | 静态库 | 通用 | |
| archive | 归档（文件） | ar 惯例 | 即静态库文件 |
| archive member | 归档成员 | ar 惯例 | |
| symbol index | 符号索引 | ar 惯例 | |
| long-name table | 长名表 | ar 惯例 | 超长成员名的存放表 |
| deterministic archive | 确定性归档 | ar 惯例 | 去除时间戳等差异 |
| ELF | ELF | 规范 | 可执行与链接格式，保留英文 |
| ELF header | ELF 头 | ELF 规范 | |
| program header | 程序头 | ELF 惯例 | |
| section header | 节头 | ELF 规范 | |
| section | 节 | ELF 规范 | 亦见"段"，本手册"节"= section |
| segment | 段 | ELF 规范 | 本手册"段"= segment，与"节"区分 |
| loadable segment | 可加载段 | ELF 规范 | |
| `.text` | 代码节（.text） | 惯例 | 指令节 |
| `.data` | 数据节（.data） | 惯例 | 已初始化可写数据 |
| `.bss` | 未初始化数据节（.bss） | 惯例 | 零初始化数据 |
| `.rodata` | 只读数据节（.rodata） | 惯例 | 字符串字面量等 |
| `.init_array` | 初始化数组节（.init_array） | 惯例 | |
| symbol | 符号 | 通用 | |
| symbol table | 符号表 | 通用 | |
| string table | 字符串表 | ELF 规范 | |
| symbol name | 符号名 | 通用 | |
| strong symbol | 强符号 | GNU ld 惯例 | |
| weak symbol | 弱符号 | GNU ld 惯例 | |
| common symbol | 公共符号 | GNU ld 惯例 | tentative definition 的目标文件形态 |
| symbol resolution | 符号解析 | 通用 | |
| multiple definition | 重复定义 | GNU ld 惯例 | |
| relocation | 重定位 | ELF/GAS 惯例 | |
| relocation entry | 重定位条目 | ELF 规范 | |
| relocation type | 重定位类型 | ELF 规范 | `R_X86_64_64` 等保留英文 |
| addend | 加数 | ELF 规范 | 重定位计算中的附加量 |
| GOT | 全局偏移表（GOT） | 惯例 | 缩写保留 |
| PLT | 过程链接表（PLT） | 惯例 | |
| PIC | 位置无关代码（PIC） | 惯例 | |
| PIE | 位置无关可执行文件（PIE） | 通用 | |
| entry point | 入口点 | 通用 | |
| entry symbol | 入口符号 | 通用 | `_start` |
| static linking | 静态链接 | 通用 | |
| dynamic linking | 动态链接 | 通用 | 可执行文件不进行动态链接、没有动态加载器；共享库可以生成 |
| static PIE | 静态 PIE（static PIE） | 通用 | 不依赖动态加载器的位置无关可执行文件 |
| position-independent executable | 位置无关可执行文件 | 通用 | PIE 的全称 |
| self-relocation | 自重定位 | 本手册 | 启动代码先重定位自身再进入 `main` |
| dynamic loader | 动态加载器 | 通用 | 本实现不提供 |
| shared object | 共享对象 | ELF 惯例 | `-shared` 产出的 `ET_DYN` 映像 |
| DT_SONAME | DT_SONAME（保留） | ELF | 共享对象的动态节名称项 |

## 6. 汇编与内联汇编

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| assembly | 汇编 | 通用 | |
| assembler | 汇编器 | 通用 | |
| assembly directive | 汇编伪指令 | GAS 惯例 | 亦见"汇编指示"，统一用"伪指令" |
| data definition directive | 数据定义伪指令 | GAS | `.byte`、`.quad` 等 |
| alignment directive | 对齐伪指令 | GAS | `.p2align`、`.balign` |
| section directive | 节伪指令 | GAS | `.section`、`.text` |
| mnemonic | 助记符 | 通用 | |
| operand | 操作数 | 通用 | |
| immediate | 立即数 | 通用 | |
| register | 寄存器 | 通用 | |
| local label | 局部标号 | GAS | `.L` 前缀 |
| AT&T syntax | AT&T 语法 | 通用 | 本工具链的输出语法 |
| Intel syntax | Intel 语法 | 通用 | |
| instruction encoding | 指令编码 | 体系结构惯例 | |
| relocation entry (asm) | 重定位条目 | ELF | 汇编器产出 |
| branch relaxation | 分支松弛 | GAS 惯例 | 短跳转放不下时改长跳转 |
| comment character | 注释字符 | GAS | `#` |
| inline assembly | 内联汇编 | GCC 惯例 | `asm`/`__asm__` |
| basic asm | 基本 asm | GCC | 不带操作数的 `asm` |
| extended asm | 扩展 asm | GCC | 带操作数与约束的 `asm` |
| asm template | 汇编模板 | GCC | |
| input operand | 输入操作数 | GCC | |
| output operand | 输出操作数 | GCC | |
| operand constraint | 操作数约束 | GCC | 如 `"r"`、`"m"`；约束字母保留英文 |
| clobber list | 破坏列表 | GCC 惯例 | 被破坏的寄存器 |
| memory clobber | 内存破坏项 | GCC | `"memory"` |
| asm qualifier | asm 限定符 | GCC | `volatile`/`inline`/`goto` |
| asm goto | asm goto | GCC | 带 `goto` 限定符、可跳转到 C 标号的扩展 asm |
| goto label list | goto 标号列表 | GCC | 最后一个冒号后的 C 标号列表，模板中用 `%l` 引用 |
| matching constraint | 匹配约束 | GCC | 数字 `0`–`9`：输入与对应编号的输出共用同一寄存器 |
| early clobber | 提前破坏 | GCC | `&` 修饰符：输出在输入被消费前写入 |
| single-alternative constraint | 单一备选约束 | GCC | `"rm"` 等多字母约束，取第一个可容纳的字母 |
| immediate constraint | 立即数约束 | GCC | `i`/`n`/`I`/`Z`，在代码生成前折叠 |
| link-time address constant | 链接期地址常量 | GCC | `&obj`、函数指示符等，折叠为 `$sym` |
| template modifier | 模板修饰符 | GCC | `%b`/`%w`/`%k`/`%q`/`%c`/`%a`/`%l` |
| operand number | 操作数编号 | GCC | `%n` 或 `%[name]` |

## 7. 优化与代码生成

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| optimization | 优化 | 通用 | |
| optimization level | 优化级别 | GCC 惯例 | `-O0`/`-O1`/`-O2` 保留 |
| constant folding | 常量折叠 | 教科书惯例 | |
| constant propagation | 常量传播 | 教科书惯例 | |
| algebraic rewrite | 代数重写 | 本手册 | 亦见"代数化简" |
| control-flow simplification | 控制流化简 | 教科书惯例 | |
| dead code elimination | 死代码消除 | 教科书惯例 | |
| inlining | 内联 | 通用 | |
| loop-invariant code motion | 循环不变外提 | 教科书惯例 | |
| strength reduction | 强度削减 | 教科书惯例 | |
| peephole optimization | 窥孔优化 | 教科书惯例 | |
| static single assignment (SSA) | 静态单赋值 | 教科书惯例 | 缩写 SSA 保留 |
| register spilling | 寄存器溢出 | 编译原理惯例 | 溢出到栈 |
| stack frame | 栈帧 | 体系结构惯例 | |
| frame pointer | 帧指针 | 体系结构惯例 | |
| red zone | 红区 | psABI 惯例 | 信号处理不得触碰 |
| callee-saved register | 被调用者保存寄存器 | psABI 惯例 | 亦称"非易失寄存器" |
| caller-saved register | 调用者保存寄存器 | psABI 惯例 | 亦称"易失寄存器" |
| calling convention | 调用约定 | psABI 惯例 | |
| argument classification | 实参分类 | psABI 惯例 | INTEGER/SSE/MEMORY 类 |
| INTEGER class | INTEGER 类 | psABI | 类名保留英文 |
| SSE class | SSE 类 | psABI | |
| MEMORY class | MEMORY 类 | psABI | |
| eightbyte | 八字节单元 | psABI 惯例 | 64 位分类单位 |
| hidden return pointer | 隐藏返回值指针 | psABI 惯例 | sret |
| register save area | 寄存器保存区 | psABI 惯例 | 变参函数 |
| stack arguments | 栈上实参 | psABI 惯例 | |
| register arguments | 寄存器实参 | psABI 惯例 | |
| fused multiply-add (FMA) | 融合乘加 | IEEE 754 惯例 | |
| population count | 置位计数 | 体系结构惯例 | 亦称"位计数"（popcount） |
| count leading zeros | 前导零计数 | 体系结构惯例 | |
| count trailing zeros | 尾随零计数 | 体系结构惯例 | |
| byte swap | 字节交换 | 体系结构惯例 | bswap |
| narrowing arithmetic | 收窄运算 | 本手册 | 产生窄结果的运算 |
| instruction scheduling | 指令调度 | 编译原理惯例 | |

## 8. 诊断与警告

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| diagnostic message | 诊断消息 | ISO | |
| severity | 严重级别 | GCC 惯例 | |
| error | 错误 | GCC 惯例 | |
| warning | 警告 | GCC 惯例 | |
| note | 注记 | GCC 惯例 | 亦见"附注" |
| pedantic | 严格的（pedantic） | GCC 惯例 | `-pedantic` 保留原文 |
| pedantic warning | 依标准警告（pedantic 警告） | GCC 惯例 | |
| fatal error | 致命错误 | GCC 惯例 | |
| error recovery | 错误恢复 | 编译原理惯例 | |
| diagnostic location | 诊断位置 | GCC 惯例 | 文件：行：列 |
| line number | 行号 | 通用 | |
| column number | 列号 | 通用 | |
| warning option | 警告选项 | GCC 惯例 | `-W…` 保留 |
| diagnostic flag | 诊断标志 | GCC 惯例 | 选项名保留英文 |
| promoted diagnostic | 被提升的诊断 | GCC 惯例 | `-Werror` 将警告提升为错误 |
| suppressed warning | 被抑制的警告 | GCC 惯例 | `-w` 抑制全部警告 |
| multiple errors per run | 一次编译多个错误 | 本手册 | |
| resynchronization | 重新同步 | 编译原理惯例 | 解析器错误恢复 |
| undeclared identifier | 未声明的标识符 | 惯例 | |
| implicit declaration | 隐式声明 | GCC 惯例 | |
| incompatible pointer types | 不兼容的指针类型 | GCC 惯例 | |
| constraint violation diagnostic | 违反约束的诊断 | ISO | |

## 9. 多线程与原子操作

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| thread | 线程 | 通用 | |
| thread of execution | 执行流 | 通用 | |
| multithreading | 多线程 | 通用 | |
| thread of control | 控制线程 | ISO | |
| thread-local storage (TLS) | 线程局部存储 | 通用 | 缩写 TLS 保留 |
| thread-local object | 线程局部对象 | ISO（C11） | |
| thread control block (TCB) | 线程控制块 | 体系结构惯例 | |
| TLS block | TLS 块 | 体系结构惯例 | |
| TLS variant | TLS 变体 | psABI 惯例 | variant II 保留英文 |
| initial-exec | initial-exec（保留） | psABI | TLS 访问模型名不翻译 |
| mutex | 互斥量 | 通用 | 亦见"互斥锁" |
| lock | 锁 | 通用 | |
| condition variable | 条件变量 | 通用 | |
| once flag | 一次性标志 | ISO（C11） | `call_once` 用 |
| spinlock | 自旋锁 | 通用 | |
| futex | futex（保留） | Linux 惯例 | 快速用户态互斥锁 |
| memory model | 内存模型 | ISO（C11） | |
| memory order | 内存序 | ISO（C11） | |
| memory ordering | 内存排序 | 通用 | |
| sequentially consistent | 顺序一致 | ISO | `seq_cst` 保留 |
| acquire | 获取 | ISO | |
| release | 释放 | ISO | |
| consume | 消费 | ISO | |
| relaxed | 宽松 | ISO | |
| read-modify-write operation | 读-改-写操作 | ISO | |
| compare-and-swap (CAS) | 比较并交换 | 通用 | 缩写 CAS 保留 |
| atomic operation | 原子操作 | ISO | |
| atomic object | 原子对象 | ISO | |
| fence | 栅栏 | ISO（C11） | 亦见"屏障"，统一用"栅栏" |
| happens-before | 先行发生 | ISO | 常保留英文 |
| thread-safe | 线程安全 | 通用 | |
| reentrant | 可重入的 | 通用 | |
| reentrancy | 可重入性 | 通用 | |
| async-signal-safe | 异步信号安全 | POSIX 惯例 | |
| signal handler | 信号处理函数 | POSIX 惯例 | |
| signal mask | 信号掩码 | POSIX 惯例 | |
| signal set | 信号集 | POSIX 惯例 | |
| trampoline | 蹦床 | 体系结构惯例 | 信号返回蹦床 |
| thread handle | 线程句柄 | 通用 | `pthread_t` |
| detached thread | 分离线程 | POSIX 惯例 | |
| joinable thread | 可结合线程 | POSIX 惯例 | |
| thread-specific data | 线程特有数据 | POSIX 惯例 | |
| thread-local storage anchor | 线程局部存储锚点 | 本手册 | TCB 兼作 TLS 锚 |
| SA_RESTART | SA_RESTART（保留） | Linux 惯例 | BSD 语义：被捕获信号中断的系统调用尽可能自动重启 |
| SA_RESTORER | SA_RESTORER（保留） | Linux 惯例 | sigaction 添加的标志，信号帧返回到信号返回蹦床 |

## 10. C 库与运行时

| 英文 | 中文译名 | 出处 | 说明 |
| --- | --- | --- | --- |
| C standard library | C 标准库 | ISO | |
| runtime library | 运行时库 | 通用 | |
| runtime | 运行时 | 通用 | |
| hosted library | 宿主库 | ISO | |
| freestanding library | 独立库 | ISO | |
| standard header | 标准头文件 | ISO | |
| header | 头文件 | 通用 | |
| include search path | 包含搜索路径 | GCC 惯例 | |
| quoted include | 引号包含 | 通用 | `#include "…"` |
| angle-bracket include | 尖括号包含 | 通用 | `#include <…>` |
| include guard | 包含保护 | 通用惯例 | 亦见"头文件保护" |
| computed include | 计算包含 | GCC 惯例 | 宏展开的头文件名 |
| nested inclusion | 嵌套包含 | ISO | |
| stream | 流 | ISO | |
| buffering | 缓冲 | ISO | |
| fully buffered | 全缓冲 | ISO | |
| line buffered | 行缓冲 | ISO | |
| unbuffered | 不缓冲 | ISO | |
| binary stream | 二进制流 | ISO | |
| text stream | 文本流 | ISO | |
| file position | 文件位置 | ISO | |
| end-of-file indicator | 文件结束指示符 | ISO | |
| error indicator | 错误指示符 | ISO | |
| formatted output | 格式化输出 | ISO | |
| conversion specification | 转换说明 | ISO | printf/scanf 的 `%…` |
| conversion specifier | 转换说明符 | ISO | `d`、`s` 等 |
| length modifier | 长度修饰符 | ISO | `l`、`ll`、`hh` 等 |
| field width | 字段宽度 | ISO | |
| precision | 精度 | ISO | |
| flag character | 标志字符 | ISO | `-`、`+`、`0` 等 |
| assignment suppression | 赋值抑制 | ISO | scanf 的 `*` |
| matching failure | 匹配失败 | ISO | |
| input failure | 输入失败 | ISO | |
| pushback | 推回 | ISO | `ungetc` |
| wide character | 宽字符 | ISO | |
| multibyte character | 多字节字符 | ISO | |
| conversion state | 转换状态 | ISO | `mbstate_t` |
| restartable | 可重启的 | ISO | `_r` 后缀函数 |
| locale | 区域设置 | ISO | 亦见"本地化环境"，统一用"区域设置" |
| C locale | C 区域设置 | ISO | |
| localeconv | localeconv（保留） | ISO | 函数名不翻译 |
| errno | errno（保留） | ISO | 错误编号 |
| error number | 错误编号 | ISO | |
| domain error | 定义域错误 | ISO | 数学函数 |
| pole error | 极点错误 | ISO | |
| range error | 值域错误 | ISO | |
| overflow | 上溢 | ISO | |
| underflow | 下溢 | ISO | |
| exit handler | 退出处理函数 | ISO | `atexit` |
| quick exit | 快速退出 | ISO | |
| exit status | 退出状态 | 通用 | |
| cleanup | 清理 | 通用 | |
| nonlocal jump | 非局部跳转 | ISO | `setjmp`/`longjmp` 保留 |
| jump buffer | 跳转缓冲区 | ISO | `jmp_buf` |
| variadic function | 可变参数函数 | ISO | |
| variable argument list | 可变实参列表 | ISO | `va_list` 保留 |
| type-generic macro | 泛型宏 | ISO（C11） | `tgmath.h` |
| checked arithmetic | 受检算术 | C23 惯例 | `stdckdint.h` |
| bounds-checking interface | 边界检查接口 | ISO 附录 K | |
| feature-refusal header | 特性拒绝头文件 | 本手册 | 缺特性时 `#error` 的头 |
| strtol family | strtol family（保留） | ISO | 函数名不翻译 |
| decimal conversion functions | 十进制转换函数 | C23 | `strtodN`/`wcstodN`/`strfromdN` 族，函数名保留英文 |
| conversion subject functions | 转换主体函数 | ISO | strtol/strtod 等函数的输入文法 |
| scanning set | 扫描集 | ISO | scanf 的 `%[` 转换 |

## 11. 预处理

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| preprocessing directive | 预处理指令 | ISO §6.10 | |
| conditional inclusion | 条件包含 | ISO §6.10.1 | |
| source file inclusion | 源文件包含 | ISO §6.10.2 | |
| macro replacement | 宏替换 | ISO §6.10.3 | 亦见"宏展开" |
| object-like macro | 类对象宏 | ISO | |
| function-like macro | 类函数宏 | ISO | |
| macro argument | 宏实参 | ISO | |
| macro expansion | 宏展开 | ISO | |
| rescanning | 重新扫描 | ISO | 展开后再次扫描 |
| hide set | 隐藏集 | 经典论文惯例 | 防止递归展开（blue paint） |
| placemarker token | 占位记号 | ISO（C99） | 空实参粘贴的产物 |
| stringize | 字符串化 | ISO §6.10.3.2 | `#` 运算符 |
| token pasting | 记号粘贴 | ISO §6.10.3.3 | `##` 运算符，亦见"记号拼接" |
| variadic macro | 可变参数宏 | ISO（C99） | |
| named variadic macro | 具名可变参数宏 | C23 | `__VA_OPT__` 保留 |
| predefined macro | 预定义宏 | ISO | |
| command-line macro | 命令行宏 | GCC 惯例 | `-D` 定义 |
| macro redefinition | 宏重定义 | ISO | |
| undefining | 取消定义 | ISO | `#undef` |
| null directive | 空指令 | ISO | 单独的 `#` |
| line control | 行控制 | ISO §6.10.4 | `#line` |
| embed directive | 嵌入指令 | C23 | `#embed` 保留 |
| binary resource | 二进制资源 | C23 | |
| pragma | 编译指示 | ISO | 亦见"杂注"，统一用"编译指示" |
| operator synonym | 运算符同义词 | ISO | `and`、`or` 等拼写 |
| digraph token | 二合字符记号 | ISO | `<:`、`%:` 等 |

## 12. 表达式与求值

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| lvalue | 左值 | ISO §6.3.2.1 | |
| rvalue | 右值 | 通用 | C 标准正文少用，多见于 C++/教程 |
| value computation | 值计算 | ISO（C11） | |
| side effect | 副作用 | ISO | |
| sequence point | 序列点 | ISO（C11） | C23 改用"先序于"关系 |
| sequenced before | 先序于 | ISO（C23） | 亦保留英文 |
| unsequenced | 非序的 | 本手册 | `[[unsequenced]]` 属性名保留 |
| indeterminately sequenced | 不定序的 | ISO | |
| order of evaluation | 求值顺序 | 通用 | |
| usual arithmetic conversions | 常用算术转换 | ISO §6.3.1.8 | 亦见"常规算术转换" |
| integer promotion | 整型提升 | ISO | 亦见"整数提升" |
| default argument promotions | 默认实参提升 | ISO §6.5.2.2 | |
| lvalue conversion | 左值转换 | ISO | 读取对象的值 |
| array-to-pointer conversion | 数组到指针转换 | ISO | 亦称"数组退化" |
| function-to-pointer conversion | 函数到指针转换 | ISO | |
| implicit conversion | 隐式转换 | ISO | |
| explicit conversion | 显式转换 | ISO | 强制转换（cast） |
| cast expression | 强制转换表达式 | ISO | |
| narrowing conversion | 收窄转换 | 本手册 | |
| constant expression | 常量表达式 | ISO §6.6 | |
| integer constant expression | 整型常量表达式 | ISO | |
| address constant | 地址常量 | ISO | |
| null pointer constant | 空指针常量 | ISO | |
| null pointer | 空指针 | ISO | |
| one-past-the-end pointer | 指向末尾之后的指针 | ISO | 亦称"越界后一位置" |
| pointer arithmetic | 指针运算 | ISO | |
| short-circuit evaluation | 短路求值 | 通用 | |
| compound assignment | 复合赋值 | ISO | |
| statement expression | 语句表达式 | GCC 惯例 | `({ ... })` |
| computed goto | 计算 goto | GCC 惯例 | 标号作为值 |
| label address | 标号地址 | GCC 惯例 | `&&label` |
| typeof expression | typeof 表达式 | GCC/C23 | `typeof` 保留 |
| constexpr object | constexpr 对象 | C23 | `constexpr` 保留 |
| nullptr constant | nullptr 常量 | C23 | `nullptr` 保留 |
| static assertion | 静态断言 | ISO（C11） | `static_assert` |
| alignment of expression | 表达式的对齐 | ISO | `_Alignof` |

## 13. 语句与控制流

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| labeled statement | 带标号语句 | ISO | |
| label | 标号 | ISO | |
| case label | case 标号 | ISO | |
| default label | default 标号 | ISO | |
| compound statement | 复合语句 | ISO | |
| expression statement | 表达式语句 | ISO | |
| selection statement | 选择语句 | ISO | |
| iteration statement | 迭代语句 | ISO | |
| jump statement | 跳转语句 | ISO | |
| loop body | 循环体 | 通用 | |
| fallthrough | 贯穿 | C23 惯例 | `[[fallthrough]]` 属性名保留 |
| unreachable code | 不可达代码 | 通用 | |
| setjmp / longjmp | setjmp / longjmp（保留） | ISO | 函数名不翻译 |
| signal-safe return | 信号安全返回 | POSIX 惯例 | |

## 14. 浮点与数学

| 英文 | 中文译名 | 出处 | 说明 |
| --- | --- | --- | --- |
| IEC 60559 | IEC 60559（保留） | ISO 附录 F | 即 IEEE 754 |
| IEEE 754 | IEEE 754（保留） | 通用 | 浮点标准名不翻译 |
| floating-point | 浮点 | 通用 | |
| floating-point environment | 浮点环境 | ISO §7.6 | `fenv.h` |
| floating-point status flags | 浮点状态标志 | ISO | |
| exception flag | 异常标志 | ISO | |
| rounding direction | 舍入方向 | ISO | |
| round-to-nearest | 就近舍入 | ISO | |
| round toward zero | 向零舍入 | ISO | |
| round upward | 向上舍入 | ISO | |
| round downward | 向下舍入 | ISO | |
| inexact | 不精确 | ISO | |
| invalid operation | 无效运算 | ISO | |
| divide-by-zero | 除以零 | ISO | |
| NaN | 非数值（NaN） | IEEE 754 | 缩写保留 |
| signaling NaN | 触发信号的 NaN | IEEE 754 | sNaN |
| quiet NaN | 安静 NaN | IEEE 754 | qNaN |
| NaN payload | NaN 载荷 | IEEE 754 惯例 | |
| infinity | 无穷大 | IEEE 754 | |
| signed zero | 带符号零 | IEEE 754 | |
| subnormal number | 次正规数 | IEEE 754 | 亦见"非规格化数" |
| significand | 尾数 | 通用 | 亦见"有效数字" |
| exponent | 指数 | 通用 | |
| correctly rounded | 正确舍入 | 数值惯例 | |
| fused multiply-add | 融合乘加 | IEEE 754 | |
| type-generic math | 泛型数学 | ISO（C11） | `tgmath.h` |
| float_t / double_t | float_t / double_t（保留） | ISO | 类型名不翻译 |
| extended-precision format | 扩展精度格式 | x86 惯例 | x87 80 位 |
| decimal floating point | 十进制浮点 | ISO | `_Decimal32`/`_Decimal64`/`_Decimal128` 及其库函数均已实现；`__STDC_IEC_60559_DFP__` 为 `202311L` |
| mathematical function | 数学函数 | ISO | |
| trigonometric function | 三角函数 | 数学惯例 | |
| hyperbolic function | 双曲函数 | 数学惯例 | |
| exponential function | 指数函数 | 数学惯例 | |
| logarithm | 对数 | 数学惯例 | |
| power function | 幂函数 | 数学惯例 | |
| nearest integer | 最接近的整数 | ISO | |
| remainder | 余数 | ISO | |
| error function | 误差函数 | 数学惯例 | erf |
| gamma function | 伽马函数 | 数学惯例 | |
| special value | 特殊值 | 数值惯例 | |
| complex arithmetic | 复数算术 | ISO 附录 G | C23 附录 G（Annex G，与 IEC 60559 兼容的复数算术）；本实现支持 `<complex.h>` |
| complex type | 复数类型 | ISO | `_Complex`、`_Complex_I`、`CMPLX` 等保留 |
| imaginary unit | 虚数单位 | ISO | 虚数单位 i，以 `_Imaginary_I` 表示 |
| MXCSR | MXCSR（保留） | x86 conventions | SSE 控制状态寄存器，浮点环境的硬件侧 |
| x87 control word | x87 控制字 | x87 conventions | 舍入方向与异常掩码的位域 |
| exception mask | 异常掩码 | x86 conventions | MXCSR 第 7–12 位（`0x1F80`） |
| rounding direction functions | 舍入方向函数 | ISO (C23) | `fegetmode`/`fesetmode`，仅保存和恢复舍入方向 |
| decimal quantum | 十进制量子 | IEEE 754 | 数值最低位有效系数数字对应的 10 的幂 |
| preferred exponent | 首选指数 | 首选指数 | 精确结果优先保留的指数（如 `1.00DD-1.00DD` 得 `0.00`） |
| cohort | 同值群 | IEEE 754 | 数值相等但量子不同的一组表示（1.5、1.50、1.500） |
| etiny | etiny 指数 | IEEE 754 | 最小次正规数的指数（emin-p+1） |
| ideal exponent | 理想指数 | IEEE 754 | 按 IEEE 754 规则精确结果应具有的指数 |
| decimal literal suffix | 十进制字面量后缀 | C23 | `df`/`dd`/`dl` 及其大写形式 |
| decimal types | 十进制类型 | ISO 附录 H | `_Decimal32`/`_Decimal64`/`_Decimal128`，本实现已支持 |

## 15. 时间

| 英文 | 中文译名 | 出处 | 说明 |
| --- | --- | --- | --- |
| calendar time | 日历时间 | ISO | |
| broken-down time | 分解时间 | ISO | `struct tm` |
| wall-clock time | 墙钟时间 | 通用 | 亦称"挂钟时间" |
| monotonic time | 单调时间 | POSIX 惯例 | `CLOCK_MONOTONIC` 保留 |
| processor time | 处理器时间 | ISO | |
| epoch | 纪元 | 通用 | Unix 纪元 |
| time zone | 时区 | 通用 | |
| UTC | UTC（保留） | 通用 | 协调世界时 |
| daylight saving | 夏令时 | 通用 | DST |
| leap second | 闰秒 | 通用 | |
| clock resolution | 时钟分辨率 | 通用 | |
| timespec | timespec（保留） | POSIX | 结构名不翻译 |

## 16. POSIX 与系统接口

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| POSIX | POSIX（保留） | IEEE 1003 | 标准名不翻译 |
| system call | 系统调用 | 通用 | |
| raw system call | 原始系统调用 | 本手册 | |
| system call wrapper | 系统调用封装 | 本手册 | |
| system call number | 系统调用号 | Linux 惯例 | |
| file descriptor | 文件描述符 | POSIX 惯例 | |
| pipe | 管道 | POSIX 惯例 | |
| fork / exec / wait | fork / exec / wait（保留） | POSIX | 函数名不翻译 |
| process | 进程 | 通用 | |
| child process | 子进程 | 通用 | |
| process termination | 进程终止 | 通用 | |
| process identity | 进程标识 | 通用 | |
| signal | 信号 | POSIX 惯例 | |
| signal disposition | 信号处置 | POSIX 惯例 | |
| terminal | 终端 | POSIX 惯例 | |
| poll | 轮询 | POSIX 惯例 | |
| scatter-gather I/O | 分散-聚集 I/O | POSIX 惯例 | readv/writev |
| auxiliary vector | 辅助向量 | Linux 惯例 | auxv |
| resource limit | 资源限制 | POSIX 惯例 | rlimit |
| memory mapping | 内存映射 | POSIX 惯例 | mmap |
| page | 页 | 系统惯例 | |
| page size | 页大小 | 系统惯例 | |
| page alignment | 页对齐 | 系统惯例 | |
| file status | 文件状态 | POSIX 惯例 | |
| file mode | 文件模式 | POSIX 惯例 | |
| permission | 权限 | POSIX 惯例 | |
| directory entry | 目录项 | POSIX 惯例 | |
| directory stream | 目录流 | POSIX 惯例 | |
| environment variable | 环境变量 | 通用 | |
| program arguments | 程序实参 | 通用 | argv |
| exit code | 退出码 | 通用 | |
| zombie process | 僵尸进程 | Unix 惯例 | |
| file system | 文件系统 | 通用 | |
| pathname | 路径名 | POSIX 惯例 | |
| canonicalization | 规范化 | 通用 | |
| real/effective user ID | 实际/有效用户 ID | POSIX | |

## 17. 本手册与项目术语

| 英文 | 中文译法 | 出处 | 说明 |
| --- | --- | --- | --- |
| lean-c23 | lean-c23（保留） | 项目 | 项目名不翻译 |
| c23cc | c23cc（保留） | 项目 | 编译器驱动命令名 |
| c23ar | c23ar（保留） | 项目 | 归档器命令名 |
| c23-objdump | c23-objdump（保留） | 项目 | 反汇编器命令名 |
| c23-unit | c23-unit（保留） | 项目 | 单元测试运行器 |
| lake build | lake build（保留） | Lean 惯例 | 构建命令 |
| Lean 4 | Lean 4（保留） | Lean 惯例 | 语言名不翻译 |
| spec lock | 规约锁定 | 项目惯例 | 锁定文件 `specs.lock.json` |
| locked file | 锁定文件 | 项目惯例 | 只读契约文件 |
| manifest | 清单 | 项目惯例 | `tasks_manifest.json` |
| receipt | 回执 | 项目惯例 | `receipt-<TASK>.json` |
| prebuilt | 预构建 | 项目惯例 | 共享预构建目录 |
| workdir | 工作目录 | 项目惯例 | 每个任务的独立目录 |
| unit test | 单元测试 | 通用 | |
| end-to-end test | 端到端测试 | 通用 | |
| negative test | 反例（负向测试） | 惯例 | |
| expected output | 期望输出 | 惯例 | |
| oracle | 参照实现 | 惯例 | 亦译"基准实现" |
| cross-validation | 交叉验证 | 惯例 | |
| receipt file | 回执文件 | 项目惯例 | |
| task branch | 任务分支 | 项目惯例 | |
| fast-forward | 快进 | Git 惯例 | |
| force push | 强推 | Git 惯例 | origin 禁止对 main 强推 |
| bare repository | 裸仓库 | Git 惯例 | |
| upstream | 上游 | Git 惯例 | |
| snapshot | 快照 | 通用 | |
| receipt JSON | 回执 JSON | 项目惯例 | |
| findings | 发现（问题清单） | 项目惯例 | |
| triage | 问题分诊 | 惯例 | |
| acceptance gate | 验收门槛 | 项目惯例 | |
| verify script | 验收脚本 | 项目惯例 | `verify_task.py` |
| harness | 测试框架 | 通用 | |
| workload | 负载 | 通用 | |
| stage | 阶段 | 项目惯例 | 子任务的阶段分组 |
| blocker | 阻塞项 | 项目惯例 | |
| wakeup | 唤醒 | 平台惯例 | |
| receipt attachment | 回执附件 | 项目惯例 | |

## 18. 译法对照速查（正文高频词）

| 英文 | 本手册统一译法 | 不采用的译法 |
| --- | --- | --- |
| translation unit | 翻译单元 | 编译单元、转换单元 |
| preprocessing directive | 预处理指令 | 预处理命令、预编译指令 |
| undefined behavior | 未定义行为 | 未定义操作 |
| implementation-defined | 实现定义 | 实现相关、实现自定义 |
| unspecified | 未指定 | 未指明、不确定 |
| constraint | 约束 | 限制、约束条件 |
| lvalue | 左值 | 左操作数 |
| rvalue | 右值 | 右操作数 |
| scope | 作用域 | 范围 |
| linkage | 链接 | 连接、联接 |
| storage duration | 存储期 | 生存期 |
| alignment | 对齐 | 对准 |
| padding | 填充 | 补白、垫料 |
| bit-field | 位域 | 位段、位字段 |
| initializer | 初始化器 | 初始化列表（指列表时可用） |
| compound literal | 复合字面量 | 复合文字、复合常量 |
| string literal | 字符串字面量 | 字符串常量（指常量语义时可用） |
| token | 记号 | 单词、标记、词法单元 |
| identifier | 标识符 | 名字 |
| declaration | 声明 | 说明 |
| definition | 定义 | |
| prototype | 原型 | — |
| argument | 实参 | 参数 |
| parameter | 形参 | 参数 |
| cast | 强制转换 | 类型转换 |
| overflow | 上溢 | 溢出 |
| underflow | 下溢 | |
| buffer | 缓冲区 | 缓存 |
| stream | 流 | |
| locale | 区域设置 | 本地化、语言环境 |
| thread | 线程 | |
| atomic | 原子 | |
| mutex | 互斥量 | 互斥锁 |
| condition variable | 条件变量 | |
| section | 节 | 段（segment 才译"段"） |
| segment | 段 | |
| relocation | 重定位 | |
| symbol | 符号 | |
| archive | 归档 | 库文件（指文件时可用） |
| linker | 链接器 | 连接器 |
| assembler | 汇编器 | |
| disassembler | 反汇编器 | |
| compiler driver | 编译器驱动 | |
| preprocessor | 预处理器 | |
| directive | 指令 | 指示 |
| pragma | 编译指示 | 杂注 |
| attribute | 属性 | |
| extension | 扩展 | |
| built-in function | 内建函数 | 内置函数 |
| undefined behavior | 未定义行为 | |
| diagnostic | 诊断 | |
| warning | 警告 | |
| error | 错误 | |
| note | 注记 | |
| pedantic | 严格的 | 拘谨的 |
| optimization | 优化 | |
| constant folding | 常量折叠 | |
| inlining | 内联 | |
| register allocation | 寄存器分配 | |
| intermediate representation | 中间表示 | |
| lowering | 降级 | |
| ratchet | 棘轮 | |
| oracle | 参照 | |
| sysroot | 系统根 | |
| startup code | 启动代码 | |
| undefined reference | 未定义引用 | |
| multiple definition | 重复定义 | |
| strong symbol | 强符号 | |
| weak symbol | 弱符号 | |
| common symbol | 公共符号 | |
| addend | 加数 | |
| GOT | 全局偏移表 | |
| PLT | 过程链接表 | |
| PIC | 位置无关代码 | |
| PIE | 位置无关可执行文件 | |
| entry point | 入口点 | |
| exit status | 退出状态 | |
| file descriptor | 文件描述符 | |
| signal | 信号 | |
| system call | 系统调用 | |
| wrapper | 封装 | |
| trampoline | 蹦床 | |
| red zone | 红区 | |
| stack frame | 栈帧 | |
| callee-saved | 被调用者保存 | |
| caller-saved | 调用者保存 | |
| eightbyte | 八字节单元 | |
| sret | 隐藏返回值指针 | |
| variadic | 可变参数 | |
| macro | 宏 | |
| expansion | 展开 | |
| rescan | 重新扫描 | |
| paste | 粘贴 | |
| stringize | 字符串化 | |
| include guard | 包含保护 | |
| header | 头文件 | |
| directive | 指令 | |
| conditional inclusion | 条件包含 | |
| computed include | 计算包含 | |
| digraph | 二合字符 | |
| trigraph | 三合字符 | |
| escape sequence | 转义序列 | |
| universal character name | 通用字符名 | |
| wide character | 宽字符 | |
| multibyte character | 多字节字符 | |
| conversion state | 转换状态 | |
| restartable | 可重启的 | |
| pushback | 推回 | |
| EOF indicator | 文件结束指示符 | |
| error indicator | 错误指示符 | |
| conversion specification | 转换说明 | |
| length modifier | 长度修饰符 | |
| field width | 字段宽度 | |
| precision | 精度 | |
| flag | 标志 | |
| suppression | 抑制 | |
| matching failure | 匹配失败 | |
| formatted I/O | 格式化输入/输出 | |
| unformatted I/O | 非格式化输入/输出 | |
| binary stream | 二进制流 | |
| text stream | 文本流 | |
| buffering | 缓冲 | |
| full buffering | 全缓冲 | |
| line buffering | 行缓冲 | |
| unbuffered | 不缓冲 | |
| file position | 文件位置 | |
| temporary file | 临时文件 | |
| exit handler | 退出处理函数 | |
| quick exit | 快速退出 | |
| nonlocal jump | 非局部跳转 | |
| jump buffer | 跳转缓冲区 | |
| setjmp context | setjmp 上下文 | |
| signal handler | 信号处理函数 | |
| async-signal-safe | 异步信号安全 | |
| thread-safe | 线程安全 | |
| reentrant | 可重入 | |
| data race | 数据竞争 | |
| memory model | 内存模型 | |
| memory order | 内存序 | |
| fence | 栅栏 | |
| volatile | volatile（保留） | |
| restrict | restrict（保留） | |
| inline | 内联 | |
| static | static（保留） | |
| extern | extern（保留） | |
| register | register（保留） | |
| auto | auto（保留） | |
| typedef | typedef（保留） | |
| struct | struct（保留） | |
| union | union（保留） | |
| enum | enum（保留） | |
| tag | 标签 | — |
| member | 成员 | |
| pointer | 指针 | |
| array | 数组 | |
| function | 函数 | |
| type | 类型 | |
| object | 对象 | |
| value | 值 | |
| expression | 表达式 | |
| statement | 语句 | |
| block | 块 | |
| scope | 作用域 | |
| namespace | 名字空间 | |
| translation unit | 翻译单元 | |
| preprocessing number | 预处理数 | |
| header name | 头文件名 | |
| comment | 注释 | |
| whitespace | 空白 | |
| newline | 换行 | |
| escape | 转义 | |
| literal | 字面量 | |
| constant | 常量 | |
| suffix | 后缀 | |
| prefix | 前缀 | |
| operator | 运算符 | |
| operand | 操作数 | |
| precedence | 优先级 | |
| associativity | 结合性 | |
| evaluation | 求值 | |
| conversion | 转换 | |
| promotion | 提升 | |
| narrowing | 收窄 | |
| truncation | 截断 | |
| rounding | 舍入 | |
| wraparound | 回绕 | |
| carry | 进位 | |
| borrow | 借位 | |
| shift | 移位 | |
| mask | 掩码 | |
| bit | 位 | |
| byte | 字节 | |
| nibble | 半字节 | |
| word | 字 | |
| doubleword | 双字 | |
| quadword | 四字 | |
| endianness | 字节序 | |
| little-endian | 小端 | |
| big-endian | 大端 | |
| two's complement | 二进制补码 | |
| sign bit | 符号位 | |
| sign extension | 符号扩展 | |
| zero extension | 零扩展 | |
| padding | 填充 | |
| alignment | 对齐 | |
| offset | 偏移 | |
| address | 地址 | |
| dereference | 解引用 | |
| aliasing | 别名 | |
| strict aliasing | 严格别名 | |
| effective type | 有效类型 | — |
| object lifetime | 对象生存期 | |
| indeterminate | 不确定 | |
| trap | 陷阱 | |
| UB | UB（保留） | |
| ABI | ABI（保留） | |
| ISA | ISA（保留） | 指令集架构 |
| SIMD | SIMD（保留） | |
| SSE | SSE（保留） | |
| x87 | x87（保留） | |
| calling convention | 调用约定 | |
| stack | 栈 | |
| heap | 堆 | |
| allocator | 分配器 | |
| slab | 对象池（slab） | |
| arena | 竞技场（arena） | |
| over-allocation | 超量分配 | |
| zero-size allocation | 零大小分配 | |
| sized deallocation | 按大小释放 | |
| leak | 泄漏 | |
| dangling pointer | 悬垂指针 | |
| use after free | 释放后使用 | |
| double free | 重复释放 | |
| memory safety | 内存安全 | |
| sanitizer | sanitizer（保留） | 消毒器、净化器 |
| fuzzing | 模糊测试 | |
| benchmark | 基准测试 | |
| profile | 剖析 | |
| regression | 回归 | |
| gate | 门槛 | |
| receipt | 回执 | |
| manifest | 清单 | |
| lockfile | 锁定文件 | |
| hook | 钩子 | |
| stub | 桩 | |
| skeleton | 骨架 | |
| contract | 契约 | |
| obligation | 义务 | |
| proof | 证明 | |
| theorem | 定理 | |
| lemma | 引理 | |
| axiom | 公理 | |
| soundness | 可靠性 | |
| completeness | 完备性 | |
| verification | 验证 | |
| validation | 确认 | |
| semantics | 语义 | |
| syntax | 语法 | |
| grammar | 文法 | |
| production | 产生式 | |
| ambiguity | 二义性 | |
| frontend | 前端 | |
| backend | 后端 | |
| pipeline | 流水线 | |
| pass | 遍 | |
| phase | 阶段 | |
| artifact | 产物 | |
| toolchain | 工具链 | |
| driver | 驱动 | |
| option | 选项 | |
| argument | 实参 | |
| default | 默认 | |
| override | 覆盖 | |
| fallback | 回退 | |
| deprecated | 已弃用 | |
| obsolete | 已过时 | |
| removed | 已移除 | |
| experimental | 实验性 | |
| stable | 稳定 | |
| regression test | 回归测试 | |
| smoke test | 冒烟测试 | |
| unit test | 单元测试 | |
| integration test | 集成测试 | |
| end-to-end | 端到端 | |
| coverage | 覆盖率 | |
| assertion | 断言 | |
| invariant | 不变量 | |
| precondition | 前置条件 | |
| postcondition | 后置条件 | |
| side condition | 附加条件 | |
| well-formed | 良构的 | |
| ill-formed | 非良构的 | |
| valid | 有效 | |
| invalid | 无效 | |
| legal | 合法 | |
| illegal | 非法 | |

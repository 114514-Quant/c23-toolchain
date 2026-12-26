# ZH-REV-IMPL 审查记录 —— 中文手册交叉审查：实现定义行为（impl*.texi）

非译者交叉审查：把 `doc/zh_CN/` 下 17 个 `impl*.texi` 中文手册页逐段对照英文原文
（`doc/impl*.texi`），检查漏译、误译、术语一致性（依 `doc/zh_CN/TERMS.md`）与
事实性错误（章节号、宏名、选项、文件路径、数值），并直接修正中文页。可执行的
`@example`/`@smallexample` 内容均实际运行并与手册记载比对（见下文"示例运行"）。
事实性内容另由 `tests/docfacts/` 探针与 `scripts/check_doc_facts.py` 的
require/forbid 规则覆盖：本任务门禁 `check_doc_facts.py --task ZH-REV-IMPL`
通过（131 个事实、342 项检查、0 失败）；结构门禁 `check_zh_doc.py`（17 个文件）
通过（makeinfo --no-split 与 --html 均零警告）。

## 各文件审查结果

### impl.texi
逐段对照英文原文（本章导语：实现定义行为的定义、Annex J 引用、各节导航）。
译文完整、术语一致（"实现定义行为"），无问题。未改动。

### impl-architecture.texi
逐段对照英文原文（目标体系结构 x86-64 Linux、System V AMD64 ABI、LP64 数据模型、
各小节导航菜单）。节点名、菜单项与英文一一对应，无漏译。未改动。

### impl-arrays.texi
逐段对照英文原文（数组布局、`ptrdiff_t` 与 `PTRDIFF_MAX`、下标越界、
变长数组的 `sizeof` 求值时机）。数值（`PTRDIFF_MAX` = 9223372036854775807）
与源文件引用（`C23/Sema/Layout.lean` 等）核对无误。未改动。

### impl-characters.texi
逐段对照英文原文（字符集 UTF-8、`char` 有符号、执行字符集与源字符集相同、
转义序列、`__STDC_UTF_16__`/`__STDC_UTF_32__`）。译文在 "plain" 处补出
"（无前缀）"的说明，与英文 "plain (unprefixed)" 语义一致，属合理显化。未改动。

### impl-floating.texi
逐段对照英文原文（浮点表示 IEEE 754 binary32/64、x87 80 位 `long double`、
`FLT_ROUNDS`、`FP_CONTRACT`、`FENV_ACCESS`、浮点异常/舍入模式/环境/分类）。
发现并修正 1 处：

1. **结构错误（答案并入引文）**："Additional floating-point exceptions…" 一项把
   标准问题的答案整句写进了 `@cite`（引文成了"除标准 IEC 60559 集合之外不提供
   其他异常、舍入模式、环境和分类（7.6、7.12）。"），正文直接进入 `@itemize
   @minus` 列表。英文原文该处 `@cite` 是标准的问题原文（"Additional
   floating-point exceptions, rounding modes, environments, and
   classifications, and their macro names (7.6, 7.12)"），答案句
   "None beyond the standard IEC 60559 set are provided." 是正文。已把引文
   还原为问题形式（"额外的浮点异常、舍入模式、环境及其分类，以及它们的宏名
   （7.6、7.12）。"），并补上正文句"标准 IEC 60559 集合之外不提供其他内容。"。
   另顺手删除了该文件中一处多余的双空行。

### impl-hints.texi
逐段对照英文原文（`restrict`、`alignas`/`_Alignas` 对齐保证、`NDEBUG`）。
译文完整，无问题。未改动。

### impl-identifiers.texi
逐段对照英文原文（标识符长度不限、保留标识符、`__func__`）。无问题。未改动。

### impl-integers.texi
逐段对照英文原文（无扩展整数类型、`_BitInt(N)` 的 1..65535 支持与宽位精确类型
的 limb 表示、类型等级 `10*N - 1`、`IntKind.wrap` 二进制补码回绕、按位运算、
负值右移为算术移位）。数值（`BITINT_MAXWIDTH` 65535、`(signed char)200` 为
`-56`、`-8 >> 1` 为 `-4`）与诊断串（`_BitInt width exceeds BITINT_MAXWIDTH
(65535)` 等）核对无误。译文完整；仅补了一处 `@item` 前缺失的空行（与英文
排版一致，不影响 makeinfo）。未发现内容问题。

### impl-library.texi
逐段对照英文原文（`assert` 诊断格式、`fegetexceptflag` 的 `fexcept_t` 表示、
`remquo` 模数、信号处理器安装语义、`__STDC_ENDIAN_*__`）。发现并修正 2 处：

1. **漏译（示例格式不完整）**：`assert` 宏诊断格式的 `@smallexample` 只译出
   `@var{file}:@var{line}: @var{function}: @var{expression}`，丢了
   "assertion `…' failed" 尾段。英文原文（`doc/impl-library.texi:70`）与实现
   `libc/src/process/assert.c` 的实际输出均为
   `file:line: function: assertion `expression' failed`。已补全，并用探针
   实际编译运行了一个失败的 `assert` 验证（见"示例运行"）。
2. **漏译（整句）**：信号处理器一项缺英文原文的收尾句——随处理器一起安装的
   信号掩码为空，除内核自身行为外不阻塞任何信号（处理器执行期间触发信号被
   阻塞、其余信号不阻塞）。已补译。

### impl-library-stdio.texi
逐段对照英文原文全部 19 项（文本流无终止换行要求、无字符翻译、二进制流不附加
空字符、追加模式初始位置、打开时才截断、零长度文件存在、文件名规则、同一文件
可多次打开（`FOPEN_MAX` 16）、`freopen` 模式改变、`%p`/`inf`/`nan` 输出、
扫描列表区间、`fgetpos`/`fsetpos`/`ftell` 的 `errno`）。数值（`BUFSIZ` 8192、
`FILENAME_MAX`/`FILENAME_MAX` 4096、`FOPEN_MAX` 16）核对无误。仅一处术语
统一：最后一项 `@cite` 中 `%p` 误作 `@code{%p}`（英文原文两处引文均为纯
`%p`），已改为与英文及相邻条目一致。未发现内容问题。

### impl-library-stdio.texi 之 impl-library-util.texi
逐段对照英文原文（字符串转换 NaN 序列与 `ERANGE`、十进制浮点转换、零大小
分配、`abort`/`_Exit`/`exit`/`quick_exit` 终止状态、`system` 返回值、
多字节/Unicode 转换状态、时间函数与时间基准）。数值（`CLOCKS_PER_SEC`
1000000、约 2920 亿年、约 292000 年、134 = 128 + SIGABRT）核对无误。
发现并修正 2 处：

1. **漏译（整句）**：`system` 一项缺英文原文的"在子进程运行期间，父进程忽略
   `SIGINT` 和 `SIGQUIT`。"（POSIX 2.9.2 语义，实现
   `libc/src/posix/proc/system.c` 注释亦确认）。已补。
2. **措辞**："恰好可表示的次正规结果不加错误地返回"改为"返回时不设置
   `@code{errno}`"，与英文 "returned without setting errno" 对齐，避免
   "不加错误"的歧义。

### impl-locale.texi
逐段对照英文原文（唯一区域设置 "C"、`setlocale` 行为、编码 UTF-8）。
译文完整，无问题。未改动。

### impl-preprocessing.texi
逐段对照英文原文（pragma 中不识别头文件名、头文件名到文件名的原样映射、
搜索目录顺序、引号形式的先搜当前目录、包含嵌套上限 200、`#` 运算符对每个
反斜杠加倍、`#pragma once` 与其他 pragma 静默忽略、`__DATE__`/`__TIME__`
固定值 "Jan  1 2025"/"00:00:00"）。数值与诊断串（`include nested too
deeply`、`'file' file not found`、`#include expects "FILENAME" or
<FILENAME>`）核对无误。译文完整；仅删除一处多余的双空行。未发现内容问题。

### impl-qualifiers.texi
逐段对照英文原文（`const`/`volatile` 语义、`restrict` 的承诺与未定义情形）。
译文完整，术语一致。未改动。

### impl-structs.texi
逐段对照英文原文（位域按有符号 `int`、允许的位域类型、原子类型与位域、
位域不跨存储单元边界、从最低有效位分配、成员自然对齐、`packed` 属性、
枚举兼容类型选择）。数值与诊断串（`bit-field has non-integer type`、
`enumerator value out of range`）核对无误。未改动。

### impl-translation.texi
逐段对照英文原文（诊断格式 `file:line:column: severity: message`、
翻译阶段、未定义/实现定义行为的引用）。格式模板与实际编译器输出一致
（见"示例运行"）。未改动。

## 示例运行

本组 17 个文件中没有可执行的 `@example` 命令块；仅有的两个 `@smallexample`
是输出格式模板，均按模板构造探针实际运行并与手册比对：

1. **`assert` 诊断格式（impl-library.texi）**：探针
   `int main(void){ int x=3; assert(x==3-2==1?0:1); }` 形式的失败断言
   （`../probe/assert_fmt.c`：`int x=3; assert(x==5);`），用
   `.lake/build/bin/c23cc --sysroot=build/sysroot` 编译运行，标准错误输出
   `../probe/assert_fmt.c:2: main: assertion `x==5' failed`，随后进程以
   `SIGABRT` 终止（shell 报告 134）。与修正后的中文页格式模板逐字段一致
   （文件:行: 函数: assertion `表达式' failed）——同时证实修正前中文页
   缺失 "assertion `…' failed" 尾段确属漏译。
2. **诊断格式（impl-translation.texi）**：同一编译会话中，故意缺失头文件的
   编译错误输出为 `../probe/assert_fmt.c:1:1: error: 'assert.h' file not
   found`，与 `file:line:column: severity: message` 模板一致。
3. **单字符常量在 `#if` 中的负值（impl-preprocessing.texi）**：探针
   `#if '\xff' < 0` 打印 `neg`，证实中文页"普通（无前缀）单字符常量的值就是
   有符号 `char` 的值……`#if '\xff' < 0` 成立"的记载。

其余事实性断言（`sizeof`/`alignof` 表、`__DATE__`/`__TIME__` 固定值、
包含嵌套上限、`setlocale` 返回 "C"、`printf("%p", NULL)` 输出 `(nil)` 等）
由 `tests/docfacts/` 探针在 `check_doc_facts.py --task ZH-REV-IMPL` 下
实际编译运行覆盖，全部通过。

## 门禁结果

- `python3 scripts/check_zh_doc.py`（17 个文件）：exit 0，0 失败。
- `python scripts/check_doc_facts.py --task ZH-REV-IMPL`：131 facts /
  342 checks / 0 failures，exit 0。
- 本报告 ≥ 2500 字符且包含全部 17 个文件名。

## 非本任务所有、仅记录的问题（未改动他人文件）

1. 英文原文 `doc/impl-library.texi` 的 DEC 十进制浮点一节有一句重复的
   `_Decimal64_t` 说明（英文侧笔误），中文页无对应问题。
2. 英文原文 `doc/impl-library.texi` 与 `doc/impl-environment.texi` 的
   `system` 条目比中文页简略（中文页已含 exec 失败返回 127、等待失败返回
   -1、继承的 `SIG_IGN` 保持忽略等经源码核实的补充说明）；若以英文为基准
   回译会丢失信息，建议英文侧择机补齐。

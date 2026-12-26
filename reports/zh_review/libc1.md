# ZH-REV-LIBC1 审查记录 —— 中文手册交叉审查：C 库部分（一）

非译者交叉审查：把 `doc/zh_CN/` 下 C 库部分（一）的 12 个中文手册页逐段对照英文
原文（`doc/libc*.texi`），检查漏译、误译、术语一致性（依 `doc/zh_CN/TERMS.md`）
与事实性错误（数字、宏、原型、实现路径），并直接修正中文页。所有 `@example`/
`@smallexample` 块逐一核对：其中除 `libc.texi` 的 sysroot 目录树外均为 C 声明/
原型或代码片段，不是可执行命令；可验证的代码片段已实际编译运行并与手册记载的
输出比对（见"示例运行记录"）。事实性内容另由 `tests/docfacts/` 的探针程序（用
`.lake/build/bin/c23cc` 编译运行）与 `scripts/check_doc_facts.py` 的 require/
forbid 规则覆盖，本任务门禁 `check_doc_facts.py --task ZH-REV-LIBC1` 通过。

## 各文件审查结果

### doc/zh_CN/libc.texi
逐段对照英文原文（库总述、组织、sysroot 布局、构建、源码区域、启动与终止、
链接、状态汇总）。核对：sysroot 目录树示例与实际 `build/sysroot/` 一致
（`include/` 下恰好 42 个公共头文件、`lib/crt1.o`、`lib/libc.a`、`libm.a`/
`libpthread.a` 等占位归档均存在）。发现并修正 1 处：内部契约头一节把流实现
类型写作 `struct _C23_FILE`，实际类型名为 `struct _c23_FILE`（与
`include/stdio.h` 的 `typedef struct _c23_FILE FILE;` 及
`libc/src/internal/stdio_impl.h` 一致），已改。

### doc/zh_CN/libc-basic.texi（`doc/zh_CN/libc-basic.texi`）
逐段对照英文原文（基础库头文件、assert、错误报告、common definitions、
stdarg、bool、对齐、noreturn、iso646 拼写、整数类型宽度、定宽整数类型、整数
转换、浮点类型）。核对：`<stddef.h>`/`<stdarg.h>`/`<stdint.h>` 等头文件内容、
`va_start`/`va_arg`/`va_copy` 语义、`bool`/`true`/`false` 拼写、`INT8_MIN`…
`INTMAX_MAX` 宏表、`imaxabs`/`imaxdiv`、整数转换的截断与模运算规则、
`float`/`double`/`long double` 的 IEEE 参数。未发现与英文原文或实现不符之处，
无问题，未改动。

### doc/zh_CN/libc-stdio.texi
逐段对照英文原文（FILE 对象、缓冲、fopen 族、字符/行 I/O、定位、错误与 EOF
指示符、perror）。核对：`typedef struct _c23_FILE FILE;` 片段与
`build/sysroot/include/stdio.h` 一致；`fseek`/`ftell`/`fgetpos`/`fsetpos`/
`rewind` 的语义与返回值。发现并修正 1 处：`fgetpos` 一节漏译出错条件——英文
原文为"当流未打开或 @var{pos} 为 @code{NULL} 时返回 @code{-1}"，中文只写了
`@var{pos}` 为 `NULL` 的情况，已补全。

### doc/zh_CN/libc-printf.texi
逐段对照英文原文（printf 族原型、格式串文法、标志/宽度/精度/长度修饰、各转
换、截断与返回值、正确舍入的十进制展开）。核对：格式串文法
`%@var{flags}@var{width}.@var{precision}@var{length}@var{conversion}` 片段；
转换列表；`%f`/`%e`/`%g` 的正确舍入说明与 glibc 一致性声明。发现并修正 3 处：
`vsnprintf` 原型漏译 `const char *restrict format` 中的 `restrict`，已补；
转换列表漏 `%F`（介于 `%f` 与 `%g`），已按英文原文补上；实现文件路径
`@file{libc/src/printf/printf.c}` 实际为 `@file{libc/src/printf/core.c}`，已改。

### doc/zh_CN/libc-scanf.texi
逐段对照英文原文（scanf 族原型、函数表、`%i` 基数前缀表、数值转换、`%p`、
`%n`、抑制赋值、空白处理、推回、宽形式）。核对：六个原型片段与
`build/sysroot/include/stdio.h` 一致（`vfscanf`/`vscanf`/`vsscanf` 均在）。
发现并修正 4 类：函数表漏 `scanf (@var{format}, @dots{})` 条目（以 `stdin`
调用 `vfscanf`）与 `vfscanf`/`vsscanf` 的 `va_list` 形式块，已补；`%i` 基数
表中嵌套标记 `@code{@code{%b}}` 改为 `@code{%b}`、`@code{0b}/@code{0b}` 改为
`@code{0b}/@code{0B}`（C23 二进制前缀）；实现路径 `@file{libc/stdio/scanf.c}`
实际为 `@file{libc/src/stdio/scanf.c}`（多处）、`@file{libc/internal/
stdio_impl.h}` 为 `@file{libc/src/internal/stdio_impl.h}`、
`@file{libc/wchar/wscanf.c}` 为 `@file{libc/src/wchar/wscanf.c}`、
`@file{libc/wchar/wfmt.h}` 为 `@file{libc/src/wchar/wfmt.h}`，均已改；另把
"字段的 longest valid prefix"改为中文"字段的最长有效前缀"。英文原文把测试
写作 `tests/fscanf_failures.c` 而中文为 `tests/c/libc/scanf/fscanf_failures.c`
（与仓库实际位置相符），判定英文原文为笔误，未改动（英文页非本任务所有）。

### doc/zh_CN/libc-conv.texi
逐段对照英文原文（strtol 族、strtod 正确舍入、strfrom 族、多字节转换）。核对：
大整数算术 1280 个 32 位 limb、double/float/x87 80 位格式参数、5000/500 位
输入上限、|log10|≤6200 与 |log2|≤16500 数值钳位、strfromd32/64/128 的 C23
文法。发现并修正 2 处：整数字符串转换一节漏译英文版的两个 `@cindex` 条目
（`integer conversion from string`、`binary prefix, strtol`），已补；
`strfrom` 一节把 `m * 5^k * 10^-k`（`k = -e`）误写为 `m * 5^e * 10^-e`（e 为
负时数学上不成立），已按英文原文改为 `@code{@var{m} * 5^@var{k} *
10^-@var{k}}`（`@code{@var{k} = -@var{e}}`）。

### doc/zh_CN/libc-string.texi
逐段对照英文原文（内存块函数、复制/拼接、比较、C 区域排序、搜索、strtok 状
态、strlen、错误消息表）。核对：错误编号表 48 行的每个值与消息（EPERM 1 …
ETIMEDOUT 110，含乱序的 97/98/111/113/114/110 行）与英文原文逐项一致；
`Success`、`Unknown error` 措辞、EWOULDBLOCK=EAGAIN 说明一致。实际运行
`strerror(9999)`/`strerror(-5)` 输出 `Unknown error 9999`/`Unknown error -5`，
与手册一致；连续两次未知错误调用复用同一静态缓冲区的行为（第二次调用覆盖第
一次的结果）也与手册描述一致。无问题，未改动。

### doc/zh/libc-stdlib.texi（`doc/zh_CN/libc-stdlib.texi`）
逐段对照英文原文（stdlib 总述、malloc 族、对齐分配、按大小释放、退出处理、
环境、整数算术、qsort/bsearch、rand/srand）。核对：小块 4080 字节上限、
64 KiB slab、16 字节头部、`EXIT_SUCCESS` 0 / `EXIT_FAILURE` 1、`RAND_MAX` =
0x7fffffff、LCG 常数 6364136223846793005 / 1442695040888963407、`srand(1)`
等价于未播种、introsort 深度限制与 16 元素插入排序阈值、div 上溢特例
`quot = numer, rem = 0`。发现并修正 2 处：整数算术一节漏译英文版首句"本节的
函数实现于 @file{libc/src/stdlib/intmath.c}"，已补；`environ` 一节漏译
`@cindex environ` 条目，已补（并在 `abs` 处补 `@cindex abs` 以保持索引完整）。

### doc/zh/libc-wchar.texi（`doc/zh_CN/libc-wchar.texi`）
逐段对照英文原文（宽字符基础、UTF-8 严格校验、拒绝规则、可重启多字节、宽字
符串/内存、宽数值转换、宽 I/O、宽格式化、宽时间格式化）。核对：校验拒绝清单
（超长、代理、>U+10FFFF、首字节 0xC0/0xC1/0xF5..0xFF、0xE0/0xED/0xF0/0xF4 的
续字节范围）、`%ls`/`%lc` 与裸 `%c`/`%s` 的翻译规则、`swprintf` 负返回值截断
约定、`wcsftime` 支持的转换表。与英文原文逐项一致，无问题，未改动。

### doc/zh/libc-time.texi（`doc/zh_CN/libc-time.texi`）
逐段对照英文原文（TIME_UTC/MONOTONIC/ACTIVE 基准、clock_t/time_t、struct
tm/timespec、asctime/strftime）。核对：TIME_* 基准到 Linux 时钟 id 的映射
（0/1/2/3）、CLOCKS_PER_SEC = 1000000L、tm 成员范围、mktime 归一化与
`(time_t)-1` 歧义、±106751991167300 天上限、strftime 转换表 34 行及 ISO 8601
周转换说明。发现并修正 1 处：英文原文 "The four @code{TIME_*} bases"（四个
基准），中文误作"这些"，已改为"四个"。

### doc/zh/libc-misc.texi（`doc/zh_CN/libc-misc.texi`）
逐段对照英文原文（tgmath、stdbit、stdckdint、complex、可选特性头）。核对：
`hypot`/`ldexp` 的类型泛型分派规则（整数实参不参与类型选择）、stdbit 各函数
的语义与返回值、stdckdint 的溢出报告约定、`complex.h` 的宏与 `CMPLX`、可选
特性头的条件定义。与英文原文逐项一致，无问题，未改动。

### doc/zh/libc-ctype-locale.texi（`doc/zh_CN/libc-ctype-locale.texi`）
逐段对照英文原文（窄字符分类十四函数、类大小、大小写映射、宽字符分类十八函
数、wctype 描述符单比特码、wctrans 描述符、locale 选择与数值格式化）。核对：
十二个窄类的类大小（62/52/2/33/10/94/26/95/32/6/26/22）、`1 << 0`…`1 << 11`
的描述符位次、`"tolower"`=1 与 `"toupper"`=2、`WEOF` = `((wint_t)-1)` 的拼
写、LC 六类与 `localeconv` 的 `struct lconv` 成员表。与英文原文逐项一致，
无问题，未改动。

## 示例运行记录

用 `.lake/build/bin/c23cc --sysroot=build/sysroot` 编译并运行以下验证程序，
输出与手册记载一致：

1. tgmath 分派：`hypot(1,2.0f)`→double `2.236068`、`hypot(1.0f,2.0f)`→
   `2.236068`、`ldexp(1.5f,4)`→float `24.000000`（整数实参不参与类型选择）。
2. stdbit：`stdc_leading_zeros((unsigned char)0xf0)`=0、
   `stdc_leading_ones((unsigned char)0xf0)`=4、`stdc_trailing_zeros(0xf000u)`=12、
   `stdc_count_ones(0xf0u)`=4、`stdc_bit_width(255u)`=8、
   `stdc_bit_floor(0x1234u)`=4096、`stdc_bit_ceil(0x7fu)`=128、
   `stdc_bit_ceil(0x80000001u)`=0。
3. ckd（stdckdint）：`ckd_add(&r,2,3)` 返回 0 且 r=5；`ckd_add(&r,INT32_MAX,1)`
   返回 1 且 r=-2147483648；`ckd_add(&rl,INT32_MAX,1)` 返回 0 且 rl=2147483648；
   `ckd_add(&u,UINT32_MAX,1u)` 返回 1 且 u=0；`ckd_add(&r8,100,100)` 返回 1 且
   r8=-56；`ckd_add(&ru8,250,10)` 返回 1 且 ru8=4；`ckd_mul(&r64,-3,5u)` 返回 0
   且 r64=-15。
4. 头文件版本宏：`__STDC_VERSION_STDDEF_H__`/`__STDC_VERSION_STDARG_H__`/
   `__STDC_VERSION_STDINT_H__`/`__STDC_VERSION_INTTYPES_H__` 均为 202311L
   （0x31647）。
5. `struct _c23_FILE`：`build/sysroot/include/stdio.h` 为
   `typedef struct _c23_FILE FILE;`。
6. sysroot 布局：`build/sysroot/include/` 恰 42 个 `.h`；`lib/` 含 `crt1.o`、
   `libc.a` 与 `libm.a`/`libpthread.a` 等空占位归档。

## 门禁结果

- `python3 scripts/check_zh_doc.py`（12 个受管中文页）：`"ok": true`，0 失败。
- `python3 scripts/check_doc_facts.py --task ZH-REV-LIBC1`：`{"ok": true, ...,
  "failures": 0}`。

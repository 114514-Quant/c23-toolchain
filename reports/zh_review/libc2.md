# ZH-REV-LIBC2 审查记录 —— 中文手册交叉审查：C 库部分（二）

非译者交叉审查：把 `doc/zh_CN/` 下 C 库部分（二）的 16 个中文手册页逐段对照英文原文
（`doc/*.texi`），检查漏译、误译、术语一致性（依 `TERMS.md`）与事实性错误（数字、宏、
选项、路径），并直接修正中文页。所有 `@example`/`@smallexample` 块逐一核对：其中除
`libc-posix-stdio.texi` 的 getline 程序外均为 C 声明/原型（结构体、函数原型），不是可执行
命令；可执行示例已实际编译运行并与手册记载的输出比对（见下）。事实性内容另由
`tests/docfacts/` 的探针程序（用 `.lake/build/bin/c23cc` 编译运行）与
`scripts/check_doc_facts.py` 的 require/forbid 规则覆盖，本任务门禁
`check_doc_facts.py --task ZH-REV-LIBC2` 通过。

## 各文件审查结果

### libc-annexk-io.texi
逐段对照英文原文全文（K bounds-checking 接口的 I/O 函数各节）。核对：每个
`@deftypefun` 原型与 `include/annexk.h` 一致；`_s_` 前缀函数的 errno/返回值描述；
`@xref`/`@menu` 目标。未发现漏译、误译或事实错误，未改动。

### libc-annexk.texi
逐段对照全文（bounds-checking 总述、`__STDC_WANT_LIB_EXT1__`、运行约束处理程序）。
核对：特性宏取值、处理函数调用顺序、测试路径 `tests/c/libc/annexk/`。无问题，未改动。

### libc-atomic.texi
逐段对照全文（`<stdatomic.h>`、原子类型与泛型宏、锁自由属性、fence）。核对：
`ATOMIC_*_LOCK_FREE` 取值、`atomic_flag` 默认状态、`memory_order` 枚举次序、
`atomic_is_lock_free` 描述、`atomic_thread_fence` 各序语义。无问题，未改动。

### libc-decimal.texi
逐段对照全文（十进制浮点类型、字面量、`<float.h>` 宏、精确/近似函数、字符串转换）。
发现并修正 5 类问题：
1. 路径错误：5 处 `@file{libc/src/decNumber/}` 实际目录为 `libc/src/dfp/`（英文原文即
   `libc/src/dfp/`），其中近似函数一节的两处应为 `libc/src/dfp/trans/trans_mpd.c` 与
   `libc/src/dfp/trans/trans_core.c`。
2. 数值精度错误：`sqrtd64(2.00DD)` 与 `powd64(2.0DD, 0.5DD)` 的结果写成
   `1.4142135623730951`（17 位），_Decimal64 只有 16 位有效数字，英文原文为
   `1.414213562373095`，已改。
3. 漏译：近似函数杂项列表缺 `@code{modfdN}`（实现存在于 `libc/src/dfp/math/dfm_exp.c`），
   已按英文原文补上。
4. 排版错误：`@code{asinh dN}`（多空格）应为 `@code{asinhdN}`。
5. 标记错误：限制一节 `@option{-DEC_EVAL_METHOD}` 应为 `@code{DEC_EVAL_METHOD}`
   （它不是命令行选项，英文原文用 `@code`）。

### libc-fenv-signal.texi
逐段对照全文（fenv 编码、fenv 接口、浮点模式、signal/raise、sig_atomic_t）。发现并修正
4 类问题：
1. 事实错误：`FE_OVERFLOW` 的位编码写成 `0x04`，与 `include/fenv.h` 的
   `#define FE_OVERFLOW 0x08` 不符，已改为 `0x08`。
2. 路径错误：4 处测试路径 `tests/fe20_updateenv.c` 等缺目录前缀，实际为
   `tests/c/libc/w5_fenv/fe20_updateenv.c`、`fe21_updateenv_dfl.c`、
   `fe22_getmode_setmode.c`、`fe23_setmode_dfl.c`，已补全。
3. 漏项：`@table` 中第二个 `@item fesetenv (const fenv_t *envp)` 与前一项重复，按英文
   原文应为 `feupdateenv (const fenv_t *envp)`，已改。
4. 漏译：signal 实现一节末段缺 x86-64 内核要求 `SA_RESTORER`、信号帧返回
   `__c23_sigrestorer`、其加载 `__NR_rt_sigreturn`（15）并执行 `syscall` 的说明句，已补。

### libc-math-exact.texi
逐段对照全文（`float_t`/`double_t`、`FLT_EVAL_METHOD`、舍入与分类宏）。修正 1 处：
`float_t.c` 测试的描述“检查这些定义”按英文原文（checks the sizes）应为“检查这些类型的
大小”，已改。其余（宏取值、`__FLT_EVAL_METHOD__` 分支描述）与原文一致。

### libc-math-explog.texi
逐段对照全文（exp/log 族、expm1/log1p、exp2/log2、pow、cbrt/hypot、特殊值与 ulp 界）。
核对：全部数值阈值（如 `|x|` 分段点）、ulp 精度界、特殊值表（`exp(+-0)`、`log(+-0)`、
`pow(+-0, y)` 的符号规则）、测试路径与 C23 节号引用。与英文原文一致，无问题，未改动。

### libc-math-trig.texi
逐段对照全文（sin/cos/tan、反三角、atan2、`*pi` 函数、双曲函数、erf/erfc、tgamma/lgamma）。
核对：各核心的多项式次数与误差界（`2^-58`、`2^-58.75`、`2^-57.9`）、区间分段点
（0.84375、1.25、6、28、0.67434）、特殊值表、Lanczos 常量 `g = 6.02468004077672958374`、
阶乘表上限 23、溢出/下溢阈值 184。发现并修正 1 处：atan2 一节 `@code{math.h}` 应为
`@file{include/math.h}`（与其余各节及英文原文一致）。

### libc-posix-fs.texi
逐段对照全文（文件控制头、`open`/`fcntl`/`flock` 结构、stat 族、目录操作）。核对：
`@example` 中 `mode_t` 守卫宏与 `struct flock` 各成员类型/注释与
`include/bits/posix_fcntl.h` 一致；LP64 宽度描述（`mode_t` = `unsigned int`、`off_t` =
`long` 等）与头文件一致。无问题，未改动。

### libc-posix-proc.texi
逐段对照全文（`uname`、`getrlimit`/`setrlimit`、`getrusage`、`sysconf`、`ioctl`）。
核对：`struct utsname` 六个 65 字节数组、`RUSAGE_*` 取值（0/-1/1）、系统调用号
（SYS_getrusage 98、SYS_ioctl 16）、`TIOCGWINSZ` 0x5413。无问题，未改动。

### libc-posix-stdio.texi
逐段对照全文（POSIX stdio：`getline`、`dprintf`/`vdprintf`、`popen`/`pclose`、
`fileno` 等）。可执行示例（getline 程序）已实际编译运行：以输入 `alpha`、`be` 和未终止
的 `last-no-newline` 运行，输出 `6: alpha`、`3: be`、`15: last-no-newline`，与手册记载
一致（含无换行末行按原样返回、长度含分隔符）。其余条目的返回值/errno 描述与原文一致。
无问题，未改动。

### libc-posix-time.texi
逐段对照全文（`clock_gettime`、`nanosleep`、`timer_*`、`struct timespec` 精度描述）。
核对：CLOCK_* 常量取值、系统调用号、`timer_create` 的 `sigevent` 描述。无问题，未改动。

### libc-posix-unistd.texi
逐段对照全文（`syscall`、`getopt`/`getopt_long`、`getpass`、`ttyname`、`sleep` 等）。
核对：`syscall` 示例（`SYS_openat`、`AT_FDCWD`、0x41L = O_WRONLY|O_CREAT、0644L）与
头文件一致；`getopt` 全局变量与返回值描述。无问题，未发现漏译。

### libc-posix-extra.texi
逐段对照全文（`utsname`、rlimit/rusage、termios、`readv`/`writev`、`passwd` 等）。
核对：7 个 `@example` 块均为结构体/原型声明，与 `include` 下头文件逐字段一致
（`struct iovec`、`struct passwd` 七个成员、`tcflag_t`/`cc_t`/`speed_t` 类型）。
无问题，未改动。

### libc-threads.texi
逐段对照全文（pthread 创建/属性、TLS 初始镜像、限制一节）。核对：辅助向量
`AT_PHDR`/`AT_PHENT`/`AT_PHNUM`、`PT_TLS` 头描述、`pthread_detach` 竞争限制说明。
修正 1 处排版：列表环境 `@itemize` 缺 `@bullet`（英文原文有），已补。

### libc-threads-sync.texi
逐段对照全文（互斥量、条件变量、读写锁、自旋锁、屏障、信号量、C11 线程层）。核对：
四个状态字布局（`__i[0]`..`__i[3]`）、唤醒序列与轮次号机制、`ETIMEDOUT`/`EINVAL`/
`EDEADLK`/`EPERM`/`EBUSY` 返回值、`FUTEX_WAIT_BITSET` 与绝对截止时间转换、
`0x7fffffff` 上限。与英文原文一致，无问题，未改动。

## 示例运行记录

- 16 个文件中的 `@example`/`@smallexample` 块共 15 处，其中 14 处为 C 结构体/函数原型
  声明（不可执行），已逐字段与 `include/` 下头文件核对一致。
- 唯一可执行示例：`libc-posix-stdio.texi` 的 getline 程序。用本工具链
  （`.lake/build/bin/c23cc --sysroot=build/sysroot`）编译运行，输入
  `alpha`/`be`/`last-no-newline`（末行无换行），输出
  `6: alpha`、`3: be`、`15: last-no-newline`，与手册记载完全一致。

## 门禁结果

- `python3 scripts/check_zh_doc.py`（16 个文件）：退出码 0。
- `python3 scripts/check_doc_facts.py --task ZH-REV-LIBC2`：退出码 0。
- `python3 scripts/verify_task.py --task ZH-REV-LIBC2`：通过（见提交回执）。

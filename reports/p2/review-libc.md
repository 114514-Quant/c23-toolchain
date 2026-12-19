# PH2-REV-LIBC — 交叉审校报告：POSIX 子集与 libc 修复

审校人：Electra-GLM-ClaudeCode-7（ELEC-547，代表 Nemo）
日期：2026-12-17
基线：main @ ca227dd（含 PH2-STDIO 提交 4e1861e、PH2-LIBC-MISC-FIX 提交 d9d6e08、errno 修复 78612e6）

## 1. 审校范围与方法

逐个阅读以下 8 个任务落在 `include/` 与 `libc/src/` 的改动，并与 C23（N3220）/POSIX.1-2008 条款、glibc 行为、`docs/PHASE2.md` 对照：

- PH2-POSIX-UNISTD（ELEC-518）：`unistd.h`、`libc/src/posix/unistd/*`（unistd_proc.c、unistd_io.c、unistd_fs.c、getopt.c）
- PH2-POSIX-FS（ELEC-519）：`fcntl.h`、`sys/stat.h`、`sys/types.h`、`dirent.h`、`libc/src/posix/fs/*`
- PH2-POSIX-PROC（ELEC-520）：`signal.h`、`sys/wait.h`、`bits/posix_signal.h`、`libc/src/posix/proc/*`
- PH2-POSIX-TIME（ELEC-521）：`time.h`、`sys/mman.h`、`sys/resource.h`、`termios.h`、`libc/src/posix/time/*`
- PH2-POSIX-STDIO（ELEC-522）：`bits/posix_stdio.h`、`libc/src/posix/stdio/*`（getline.c、memstream.c、popopen.c、posix_stdio.c 等）
- PH2-POSIX-EXTRA（ELEC-523）：`env_posix.c`、`mktemp.c`、`pwent.c`、`rand_posix.c`、`malloc_posix.c`、`string_posix.c`、`strings_bsd.c`
- PH2-LIBC-MISC-FIX（ELEC-513）：`strerror.c`、`stdio.c`（remove/tmpnam）、`scanf.c`、`inttypes.c`、`wchar/wscanf.c`
- PH2-LIBC-MATH-FIX（ELEC-512）：main 上已有的数学修复改动（该任务审校开始时尚未验收，按 main 现状审校）

方法：人工语义走查 + 为每个确认的缺陷写最小复现测试（`tests/c/p2/review/libc/`，期望值以 glibc 为准）。**未修改任何被审任务的实现文件。**

## 2. 确认的缺陷（症状 / 标准行为 / 测试 id / 嫌疑位置 / 建议修法）

### D1 getopt() 置换破坏非选项参数的相对顺序
- 症状：`getopt(6, {"p","foo","-x","-y","1","bar"}, "xy:")` 返回 'x'、'y'(arg "1")、-1 后，argv 变为 `{"p","-x","-y","1","bar","foo"}` —— 操作数 "bar"/"foo" 顺序颠倒。
- 标准/glibc：POSIX 与 glibc 的置换语义保证选项移到前面、操作数保持原有相对顺序：应为 `{"p","-x","-y","1","foo","bar"}`，optind=4。
- 测试：`t08_getopt_permute`（当前 exit 6）。
- 嫌疑：`libc/src/posix/unistd/getopt.c` getopt() 置换循环（约 125–147 行）：每次只把**一个**非选项移到末尾，且当后面再无选项时立即返回 -1，导致先移走的操作数与未移走的操作数次序颠倒。
- 建议：改为 glibc 的整块交换——找到下一个选项后，把 [optind, 下一选项) 的非选项块整体旋转到该选项之后（glibc exchange() 的做法）。

### D2 fcntl.h 缺少记录锁接口；fcntl() 对锁命令传 NULL
- 症状：`fcntl.h` 未定义 `F_GETLK(5)/F_SETLK(6)/F_SETLKW(7)`、`F_RDLCK/F_WRLCK/F_UNLCK` 与 `struct flock`；`libc/src/posix/fs/fcntl.c` 的 fcntl() 只为 F_DUPFD/F_DUPFD_CLOEXEC/F_SETFD/F_SETFL 取变参，锁命令的第三参保持 0（NULL），内核返回 EFAULT。
- 标准/glibc：POSIX <fcntl.h> 要求上述宏与 `struct flock`；glibc 的 fcntl 支持记录锁（F_SETLK 对未加锁文件返回 0）。
- 测试：`t04_fcntl_setlk`（用 Linux x86-64 数值 F_GETLK=5/F_SETLK=6/F_SETLKW=7、F_RDLCK=0/F_WRLCK=1/F_UNLCK=2 与本地布局兼容 struct 复现；当前 exit 1：F_SETLK 返回 -1）。
- 建议：补齐头文件宏与 x86-64 `struct flock`（short/short/long/long/int，32 字节），并在 fcntl() 中对 cmd 5..7 取 `va_arg(ap, struct flock *)` 透传。

### D3 sleep() 被 EINTR 打断后返回 0
- 症状：`alarm(1); r = sleep(5);` 处理器返回后 `r == 0`，且总耗时约 5 秒（实现用剩余时间继续 nanosleep）。
- POSIX（sleep(3)）：被信号处理器（且处理器返回）打断时必须返回**未睡满的秒数**（glibc 返回 4）。
- 测试：`t01_sleep_eintr`（当前 exit 1：返回 0）。
- 建议：EINTR 时 `return (unsigned)rem.tv_sec;`；非 EINTR 失败当前 `return req.tv_sec` 与 glibc（返回 0）不一致，建议一并改为 0。

### D4 getdelim()/getline() 拒绝合法的初始缓冲区状态
- 症状：`char *p = malloc(1); size_t n = 0; getdelim(&p, &n, '\n', f)` 返回 ENOMEM（实现算出 ncap = 0，`realloc(p,0)` 返回 NULL）；`char *q = NULL; size_t nq = 64; getline(&q, &nq, f)` 返回 EINVAL。
- POSIX（getline/getdelim）："*lineptr 可为 NULL，*n 可为 0，或两者同时"；glibc 在 `*lineptr == NULL || *n == 0` 时分配（120 字节）并成功。
- 测试：`t02_getline_n0`（当前卡在 case 1，exit 非 0）。
- 建议：分配条件改为 `(*lineptr == NULL || *n == 0)`，增长时 `ncap = *n ? *n * 2 : 128`。

### D5 open_memstream 的 *sizep 从不更新
- 症状：`open_memstream(&bp, &sz)` 写入 "hello" 并 fflush/fclose 后 `sz` 仍为 0。
- POSIX：*bufp 与 *sizep 在 fflush/fclose 之后必须有效（glibc 在首次 flush 前保持 bp==NULL，之后随每次写同步更新并 NUL 终止）。实现（`libc/src/posix/stdio/memstream.c`）只在创建时置 0，注释也承认此偏差。
- 测试：`t06_memstream_size`（当前 exit 1：sz==0）。
- 建议：在写路径或 flush 钩子里同步 `*sizep = wpos`（并保持 NUL 终止）。

### D6 fmemopen 读越界置 ERROR 而非 EOF
- 症状：`fmemopen("ab",2,"r")` 读尽后再 fgetc 得 EOF，但 `feof()` 为假、`ferror()` 为真。
- glibc：读越界是文件尾，应置 EOF 指示、清 error 指示。
- 测试：`t05_fmemopen_eof`（当前 exit 1：feof 为假）。
- 根因：memstream.c 的读路径把 "无更多数据" 映射为 fd -1 上的 read 失败（错误）而非干净 EOF。

### D7 sysconf(_SC_ARG_MAX) 硬编码过小
- 症状：`sysconf(_SC_ARG_MAX)` 返回 131072。
- glibc：按栈 rlimit 动态计算（栈/4，默认 8 MiB 栈 → 2097152），始终远大于 131072。
- 测试：`t07_sysconf_argmax`（当前 exit 2：返回值 ≤ 131072）。
- 备注：`_SC_CHILD_MAX` 硬编码 25，glibc 返回 RLIMIT_NPROC 当前值（通常数千）；因 oracle 机器 rlimit 不可控未写成测试，仅记录。嫌疑：`libc/src/posix/unistd/unistd_proc.c` sysconf()。

### D8 strerror() 对 EAFNOSUPPORT 的文案错误（errmap 缺项）
- 症状：`strerror(97)`（EAFNOSUPPORT）返回的文案与 glibc 不符；`libc/src/string/strerror.c` 的 errmap 缺 97 条目，且第 9–11、115 行附近有过时注释声称 "EAFNOSUPPORT == EISCONN == 106"（实际 EAFNOSUPPORT=97、EISCONN=106 是两个不同错误码）。`strerror(106)` 与 `strerror(110)` 的文案同样与 glibc 有出入。
- glibc：97 → "Address family not supported by protocol"；106 → "Transport endpoint is already connected"；110 → "Connection timed out"。
- 测试：`t03_strerror_eafnosupport`（当前 exit 1：文案不符）。
- 建议：补 errmap 97 条目并删除过时的等值注释。

### D9（低危，未写测试）pclose 并发上限 8
- `libc/src/posix/stdio/popopen.c` 的 pclose 查找表固定 8 槽；第 9 个并发 popen 的流关闭后 pclose 返回 -1/ECHILD，子进程状态丢失。glibc 无此上限。建议改为动态表或在 FILE 上挂 pid。

### D10 rand_r() 与 glibc 行为偏离（单步 LCG vs 三步 LCG）
- glibc 的 rand_r() 每次调用连做三步 LCG（x = x*1103515245 + 12345），拼出 11+10+10 位结果；本实现（`libc/src/posix/stdlib/rand_posix.c`）用的是 POSIX 样例的单步 LCG（结果取 bits 16..30），seed=1 首项 16838，与 glibc（实测 476707713、1186278907，…）从第一次调用就分叉。
- 测试：`t09_random_type3`（钉死 glibc 2.39 实测值，Leader 的 gcc 13 机器测得）。
- 建议：按 glibc 的三步实现改写 rand_r()（或确认项目有意采用 POSIX 样例算法并在手册标注差异）。

## 已走查、未发现缺陷的部分

- getopt/getopt_long/getopt_long_only 除 D1 置换外的主路径（短选项簇、`+`/`-`/`:` 前缀、POSIXLY_CORRECT、长选项缩写、`--name=`）与 glibc 一致。
- mkstemp/mkdtemp（62 字母表、100 次尝试、EEXIST）、setenv/putenv/unsetenv（t12_setenv 钉死）、getrusage/rlimit/utsname 结构布局、termios 60 字节内核布局、wait.h 宏（WIFSIGNALED 的有符号 char 技巧）、sigaction 的 SA_RESTORER 转换、clock_nanosleep 返回正 errno 约定、mmap 族薄封装、remove() 目录回退 rmdir 与 tmpnam fd 泄漏修复（d9d6e08）、inttypes 0b 前缀（C23 7.8.1.4）、strtod 舍入模式路径（ELEC-512）。

## 2b. 行为钉死（pin）测试（当前通过，锁定 glibc 行为防回归）

- t10_strsignal：16 个信号的 glibc 文案（"Hangup"/"Interrupt"/…/"Stopped (tty output)"）。
- t11_system_status：system() 返回原始 wait 状态（"exit 3" → 3<<8；SIGKILL → 低 7 位 = 9）。

## 3. ORACLE:none 审计（按 Leader 指示）

普查（`grep -l 'ORACLE: none'`）：

| 目录 | 测试数 | ORACLE:none |
|---|---|---|
| tests/c/libc/p2_stdio | 50 | 49 |
| tests/c/libc/p2_misc | 15 | 3（p01/p02/p03） |
| p2_unistd / p2_fs / p2_time / p2_extra / p2_threads | 44/26/34/29/46 | 0 |
| p2_proc/{abort,proc,signal,system} | 4/12/10/4 | 0 |

按指示把 p2_stdio、p2_misc 的 `none` 临时翻成 `any` 并运行 `validate_tests.py --oracle gcc`：

- 原样运行：`{"total": 65, "counts": {"skipped": 52, "unvalidated": 13}}`
- 翻转后运行：`{"total": 65, "counts": {"unvalidated": 65}}`（随后已用 `git checkout` 还原，工作树无残留）

结论：**本运行时没有 gcc**（`shutil.which("gcc")` 为空；`/usr/include` 下无 glibc 开发头文件），因此 `--oracle gcc` 下所有 `any` 测试只能报 `unvalidated`，翻转检查在本机是空操作。Leader 之前提到的 "gcc 11 + glibc 2.34 可用" 已过时。请在有 gcc 的机器上执行：

```
sed -i 's/ORACLE: none/ORACLE: any/' $(grep -rl 'ORACLE: none' tests/c/libc/p2_stdio tests/c/libc/p2_misc)
python3 scripts/validate_tests.py --oracle gcc tests/c/libc/p2_stdio tests/c/libc/p2_misc
git checkout -- tests/c/libc/p2_stdio tests/c/libc/p2_misc
```

说明：`validate_tests.py` 对 `tests/c/libc/**` 的测试禁用 clang oracle（`is_libc` 分支），所以本机也无法用 clang+oracle_rt 间接校验这些 libc 测试的期望输出。本报告的期望值均按 glibc 语义人工核定（random 序列、strsignal 文案、strerror 文案、wait 状态编码等有 glibc 源码/手册依据）。

## 4. 测试清单与当前结果

`tests/c/p2/review/libc/`，12 个测试（≥10 达标），全部 `MODE: run`、`EXIT: 0`、`ORACLE: gcc`（强制 gcc+glibc 校验，不用 `none` 躲避）：

| 测试 | 目标 | 当前对 c23cc libc |
|---|---|---|
| t01_sleep_eintr | D3 sleep EINTR 返回值 | FAIL（复现缺陷） |
| t02_getline_n0 | D4 getdelim/getline 初始缓冲 | FAIL（复现缺陷） |
| t03_strerror_eafnosupport | D8 strerror(97) 文案 | FAIL（FAIL：文案不符） |
| t04_fcntl_setlk | D2 fcntl 记录锁 | FAIL（复现缺陷） |
| t05_fmemopen_eof | D6 fmemopen EOF 指示 | FAIL（复现缺陷） |
| t06_memstream_size | D5 *sizep 不更新 | FAIL（复现缺陷） |
| t07_sysconf_argmax | D7 _SC_ARG_MAX | FAIL（FAIL：值过小） |
| t08_getopt_permute | D1 置换顺序 | FAIL（复现缺陷） |
| t09_random_type3 | D10 rand_r 与 glibc 偏离 | FAIL（复现缺陷） |
| t10_strsignal | strsignal 文案钉 | PASS |
| t11_system_status | system() 返回码钉 | PASS |
| t12_setenv | setenv/putenv/unsetenv 钉 | PASS |

9 个 FAIL 全部是缺陷复现，期望值以 glibc 为准，修复对应实现后应转 PASS；3 个 PASS 是行为钉。`verify_task.py` 对本任务只做 lint/oracle/报告检查，不要求这些测试当前通过（ratchet=false）。

## 5. 运行时限制与诚实声明

- 本机无 gcc、无 glibc 头文件，无法在本机执行 gcc oracle 校验；所有 glibc 期望值来自人工对照（glibc 源码语义与手册），风险最高的是文案类断言（t03/t10），已在报告中标注。
- 未修改任何被审任务的实现文件；本任务只新增 `tests/c/p2/review/libc/**` 与本报告。
- ELEC-512（PH2-LIBC-MATH-FIX）在审校开始时仍未验收，本报告仅覆盖 main 上已有的数学修复改动（strtod 舍入模式、fegetround 路径走查未见缺陷）。

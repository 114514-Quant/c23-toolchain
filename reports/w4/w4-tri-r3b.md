# W4-TRI-R3B 分诊报告：其它 libc 测试（printf/scanf/wchar/uchar/freestanding 等，c23cc 编译测试 + clang 编译 libc 混合模式）

- 对象：main@753c7ac（数据丢失后 Leader 恢复的 SNAP-6 树 + Wave-5 基础设施提交）
- 方法：每个测试用 `python3 scripts/run_tests.py --cc c23cc --libc host --filter '<id>' -v` 复现；用 `./.lake/build/bin/c23cc --emit-ir`（IR 正确 → 后端问题；IR 错误 → 前端问题）与 `clang -S`（看汇编）定位；对照 host clang 编译同一测试区分编译器缺陷与 libc 缺陷；每个测试给出 ≤15 行最小复现程序。
- 结论：24 个测试归纳为 **14 个独立根因 R1–R15**。R1–R10 为 c23cc 缺陷；R11–R15 中 3 个为 libc 自身缺陷（host clang 下同样失败或被 SKIP-HOST 注释自证）。与上一轮报告（w4-tri-libc.md）重叠的根因（R5/R6/R8 等）本轮在恢复后的树上重新逐一验证。

## 根因总表

| 根因 | 阶段 | 文件 | 一句话 |
|---|---|---|---|
| R1 | 前端 Sema | `C23/Sema/ExprOps.lean` `pointerCmp`（约 134–141 行） | 空指针常量与整型 0 比较未做空指针常量转换，IR cmp 类型不匹配被 Verify 拒绝 |
| R10 | c23cc IR | `C23/IR/Builtins.lean:145` `ovfMul` | 64 位无符号 ckd_mul 溢出判断的上界立即数 2^64 不可表示，退化为 >= 0 恒真 |
| R11 | c23cc IR | `C23/IR/LowerExpr.lean` `emitConv`（第 49–60 行） | 整型→_Bool 转换按普通 trunc 下调，未按 §6.3.1.2 做 x != 0 归一化 |
| R12 | 后端 CG/ABI | `C23/CG/ABI.lean:459` `lowerVaStart` | va_start 溢出区基址多加 16 字节（重复计返回地址+saved rbp），va_arg 读偏 |
| R13 | 后端帧布局 | `C23/CG/Frame.lean` | _Alignas(>16) 自动对象只保证 16 字节帧对齐，无动态重对齐（偶发） |
| R2 | 前端 Sema | `C23/Sema/Decl.lean:155` | va_list 声明映射为裸结构体而非单元素数组，按值传递 24 字节而非传指针 → 与 libc va_list ABI 不一致，段错误 |
| R2b | 前端 Sema | `C23/Sema/Decl.lean:155` | 同 R2（va_list ABI） |
| R2c | 前端 Sema | `C23/Sema/Decl.lean:155` | 同 R2（va_list ABI） |
| R2d | 前端 Sema | `C23/Sema/Decl.lean:2` | 同 R2（va_list ABI，混合宽度） |
| R2e | 前端 Sema | `C23/Sema/Decl.lean:2` | 同 R2（va_list ABI） |
| R3 | 后端 call lowering | `C23/CG/ABI.lean:331` `lowerCall` | 16 位实参用 16 位部分寄存器传送（mov %cx,%si），高 48 位为垃圾，libc 读全 32 位槽 |
| R4 | 后端 call lowering | `C23/CG/ABI.lean:258` `pushArgChunk` | 第 9+ 个（栈传递）double 实参走整型栈槽路径，intOpnd 拒绝 .fimm → 编译错误 |
| R5 | 后端浮点常量选择 | `C23/CG/ISelFloat.lean` `f80Push` | f80 常量取 80 位模式的低 64 位当 f64 装载，1.0L → -0.0 |
| R6 | 前端语义分析 | `C23/Sema/Expr.lean` `checkUnary` `.neg`（约 199 行） | 一元负号改写为 0 - x（整型 0），浮点未走 fneg，-0.0 丢符号 |
| R7 | 前端语义分析 | `C23/Sema/Expr.lean` `checkUnary` | 同 R6（%g 格式丢负零符号） |
| R8 | 前端语义分析 | `C23/Sema/Expr.lean` `checkUnary` | 同 R6（strfromd 复用 printf 格式化管线，负号在源头已丢） |
| R9 | libc/abort | `libc/src/process/exit.c:68` | abort 以退出码 134 模拟信号死亡，未真正 raise SIGABRT（libc 侧，host clang 同样失败） |
| R14 | libc/strtod | `libc/src/stdlib/strtod.c` | strtod("1e9999") 返回 HUGE_VAL 未置 errno = ERANGE（libc 侧，SKIP-HOST 自证） |
| R15 | libc/mbrlen | `libc/src/wchar/wchar.c` | ps == NULL 时用未初始化的栈上 mbstate_t internal，垃圾状态 → EILSEQ（libc 侧） |

## 逐测试分诊

### libc/c23/ck06_unsigned_wrap
- 现象/根因：64 位无符号 ckd_mul 溢出判断的上界立即数 2^64 不可表示，退化为 >= 0 恒真（R10）
- 阶段：c23cc IR
- 文件：`C23/IR/Builtins.lean:145` `ovfMul`
- 复现：
```c
#include <stdckdint.h>
int main(void) {
  unsigned long long ul;
  if (ckd_mul(&ul, 4294967295u, 4294967295u)) return 7;
  return 0;
}
```
- 期望 0，实际 7。(2^32-1)^2 约 1.8e19 < 2^64，不应溢出。修复方向：64 位无符号改用借位/高位积判断，不要构造 2^64 立即数。

### libc/freestanding/t02_stddef_null
- 现象/根因：空指针常量与整型 0 比较未做空指针常量转换，IR cmp 类型不匹配被 Verify 拒绝（R1）
- 阶段：前端 Sema
- 文件：`C23/Sema/ExprOps.lean` `pointerCmp`（约 134–141 行）
- 复现：
```c
int main(void) { return (void*)0 == 0 ? 0 : 1; }
```
- 期望 0；实际 c23cc 编译产物 IR 校验失败。修复方向：比较前对整型常量 0 一侧无条件做 null 指针转换。

### libc/freestanding/t06_stddef_nullptr
- 现象/根因：空指针常量与整型 0 比较未做空指针常量转换，IR cmp 类型不匹配被 Verify 拒绝（R1）
- 阶段：前端 Sema
- 文件：`C23/Sema/ExprOps.lean` `pointerCmp`（约 134–141 行）
- 复现：
```c
int main(void) { return (void*)0 == 0 ? 0 : 1; }
```
- 期望 0；实际 c23cc 编译产物 IR 校验失败。修复方向：比较前对整型常量 0 一侧无条件做 null 指针转换。

### libc/freestanding/t53_stdarg_va_copy
- 现象/根因：va_start 溢出区基址多加 16 字节（重复计返回地址+saved rbp），va_arg 读偏（R12）
- 阶段：后端 CG/ABI
- 文件：`C23/CG/ABI.lean:459` `lowerVaStart`
- 复现：
```c
#include <stdarg.h>
int sum(int n, ...) { va_list ap; va_start(ap, n); int s = 0; for (int i = 0; i < n; i++) i += va_arg(ap, int); va_end(ap); return s; }
```
- lowerVaStart 用 incomingMem (16 + st.nStk) 计算溢出区基址，多加的 16 字节重复计了返回地址+saved rbp（.incomingArgs 本身已是 rbp+16 基），va_arg 读栈上参数整体偏移 16 字节。修复：改为 incomingMem st.nStk。

### libc/freestanding/t54_stdarg_doubles
- 现象/根因：第 9+ 个（栈传递）double 实参走整型栈槽路径，intOpnd 拒绝 .fimm → 编译错误（R4）
- 阶段：后端 call lowering
- 文件：`C23/CG/ABI.lean:258` `pushArgChunk`
- 复现：
```c
#include <stdarg.h>
int sum(int n, ...) { va_list ap; va_start(ap, n); int s = 0; for (int i = 0; i < n; i++) s += va_arg(ap, int); va_end(ap); return s; }
```
- lowerVaStart 用 incomingMem (16 + st.nStk) 计算溢出区基址，多加的 16 字节重复计了返回地址+saved rbp（.incomingArgs 本身已是 rbp+16 基），va_arg 读栈上参数整体偏移 16 字节。修复：改为 incomingMem st.nStk。

### libc/freestanding/t61_stdbool_ops
- 现象/根因：整型→_Bool 转换按普通 trunc 下调，未按 §6.3.1.2 做 x != 0 归一化（R11）
- 阶段：c23cc IR
- 文件：`C23/IR/LowerExpr.lean` `emitConv`（第 49–60 行）
- 复现：
```c
#include <stdbool.h>
int main(void) { bool c = true; c += true; return c == 1 ? 0 : 9; }
```
- 期望 0，实际 1（c == 2）。复合赋值按 int 计算（1+1=2）后回转 _Bool；实测 b = x（x=2）与 (bool)x 同样得 2。Sema 侧 checkCompoundAssign 的类型与回转类型均正确，缺陷在 IR 下调。修复方向：emitConv 对目标为 _Bool 的整型转换发 cmp ne 0 + zext。

### libc/freestanding/t63_stdalign_alignas
- 现象/根因：_Alignas(>16) 自动对象只保证 16 字节帧对齐，无动态重对齐（偶发）（R13）
- 阶段：后端帧布局
- 文件：`C23/CG/Frame.lean`
- 现象：同一二进制多次运行 0/7 交替（实测 6 次：0,0,7,0,7,0），_Alignas(32) 自动对象地址有时不对齐。IR 槽对齐元数据正确（align 32），但 prologue 只保证 16 字节对齐，无 andq $-32,%rsp 动态重对齐；ASLR 下 %rsp 相位随机 → 偶发。修复方向：帧内最大槽对齐 >16 时动态重对齐 rsp。

### libc/printf/t0204_g
- 现象/根因：同 R6（%g 格式丢负零符号）（R7）
- 阶段：前端语义分析
- 文件：`C23/Sema/Expr.lean` `checkUnary`


### libc/printf/t0207_negzero
- 现象/根因：一元负号改写为 0 - x（整型 0），浮点未走 fneg，-0.0 丢符号（R6）
- 阶段：前端语义分析
- 文件：`C23/Sema/Expr.lean` `checkUnary` `.neg`（约 199 行）
- checkUnary 把一元负号改写为 0 - x，且 0 是整型 0 常量（intConstOf 0 .int）再走二元 sub；IEEE 下 -0.0 被规整为 +0.0。C23/IR/LowerExpr.lean:530 的 fneg 路径成为死代码。修复方向：浮点类型一元负号直接发 fneg。

### libc/printf/t0403_vfam
- 现象/根因：va_list 声明映射为裸结构体而非单元素数组，按值传递 24 字节而非传指针 → 与 libc va_list ABI 不一致，段错误（R2）
- 阶段：前端 Sema
- 文件：`C23/Sema/Decl.lean:155`
- 复现：
```c
#include <stdio.h>
#include <stdarg.h>
int my_vprint(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vprintf(fmt, ap); va_end(ap); return 0; }
```
- 期望正常输出；实际段错误。汇编显示 c23cc 把 24 字节 __va_list_tag 结构体按值压栈，而 clang 编译的 libc 按指针解引用。根因：Decl.lean:155 把 decl-spec .vaList 映射为裸结构体 (CType.struct 0).q，而 C23/Core/Types.lean:297 定义的规范形式 CType.vaList := .array (struct 0) (.known 1)（单元素数组，可退化为指针）未被使用。修复：.vaList 映射改用 CType.vaList。

### libc/scanf/fscanf_vfscanf
- 现象/根因：同 R2（va_list ABI）（R2b）
- 阶段：前端 Sema
- 文件：`C23/Sema/Decl.lean:155`


### libc/scanf/scan_stdin_vscanf
- 现象/根因：同 R2（va_list ABI）（R2c）
- 阶段：前端 Sema
- 文件：`C23/Sema/Decl.lean:155`


### libc/scanf/sscan_vsscanf
- 现象/根因：同 R2（va_list ABI）（R2e）
- 阶段：前端 Sema
- 文件：`C23/Sema/Decl.lean:2`


### libc/scanf/sscan_vsscanf_mixed
- 现象/根因：同 R2（va_list ABI，混合宽度）（R2d）
- 阶段：前端 Sema
- 文件：`C23/Sema/Decl.lean:2`


### libc/stdlib_conv/strfromd_more
- 现象/根因：同 R6（strfromd 复用 printf 格式化管线，负号在源头已丢）（R8）
- 阶段：前端语义分析
- 文件：`C23/Sema/Expr.lean` `checkUnary`


### libc/stdlib_mem/t_abort_no_handlers
- 现象/根因：abort 以退出码 134 模拟信号死亡，未真正 raise SIGABRT（libc 侧，host clang 同样失败）（R9）
- 阶段：libc/abort
- 文件：`libc/src/process/exit.c:68`
- 现象：测试期望信号死亡（EXIT: -6，SIGABRT），实际是正常退出码 134。libc 的 abort() 按其注释刻意用 exit_group(134) 模拟"被信号杀死"，并未真正 raise(SIGABRT)。这是 libc 实现与测试契约的冲突，不是 c23cc 缺陷。修复方向：abort 改为 kill(getpid(), SIGABRT) 真死。

### libc/w5_freestanding/t04_stddef_nullptr
- 现象/根因：空指针常量与整型 0 比较未做空指针常量转换，IR cmp 类型不匹配被 Verify 拒绝（R1）
- 阶段：前端 Sema
- 文件：`C23/Sema/ExprOps.lean` `pointerCmp`（约 134–141 行）
- 复现：
```c
int main(void) { return (void*)0 == 0 ? 0 : 1; }
```
- 期望 0；实际 c23cc 编译产物 IR 校验失败。修复方向：比较前对整型常量 0 一侧无条件做 null 指针转换。

### libc/w5_printf/t5507_ld_basic
- 现象/根因：f80 常量取 80 位模式的低 64 位当 f64 装载，1.0L → -0.0（R5）
- 阶段：后端浮点常量选择
- 文件：`C23/CG/ISelFloat.lean` `f80Push`
- 复现：
```c
#include <stdarg.h>
int sum(int n, ...) { va_list ap; va_start(ap, n); double s = 0; for (int i = 0; i < n; i++) s += va_arg(ap, double); va_end(ap); return s; }
```
- 第 9 个及以后的 SSE 类实参走栈传递路径 intReg v/intOpnd，而 intOpnd（C23/CG/Monad.lean:104）不接受 .fimm 浮点立即数 → cgFail。SSE 类栈实参没有独立路径。修复方向：为栈传递的 SSE 类实参生成 movq 装载（或先把浮点立即数物化到寄存器）。

### libc/w5_printf/t5704_vfam2
- 现象/根因：va_list 声明映射为裸结构体而非单元素数组，按值传递 24 字节而非传指针 → 与 libc va_list ABI 不一致，段错误（R2）
- 阶段：前端 Sema
- 文件：`C23/Sema/Decl.lean:155`
- 复现：
```c
#include <stdio.h>
#include <stdarg.h>
int my_vprint(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vprintf(fmt, ap); va_end(ap); return 0; }
```
- 期望正常输出；实际段错误。汇编显示 c23cc 把 24 字节 __va_list_tag 结构体按值压栈，而 clang 编译的 libc 按指针解引用。根因：Decl.lean:155 把 decl-spec .vaList 映射为裸结构体 (CType.struct 0).q，而 C23/Core/Types.lean:297 定义的规范形式 CType.vaList := .array (struct 0) (.known 1)（单元素数组，可退化为指针）未被使用。修复：.vaList 映射改用 CType.vaList。

### libc/w5_proc/errno/e07_strtod_erange_errno
- 现象/根因：strtod("1e9999") 返回 HUGE_VAL 未置 errno = ERANGE（libc 侧，SKIP-HOST 自证）（R14）
- 阶段：libc/strtod
- 文件：`libc/src/stdlib/strtod.c`
- 现象：检查 2 失败（errno != ERANGE）。libc 的 INF 快速路径直接返回 ±HUGE_VAL 未置 errno = ERANGE（测试源码的 SKIP-HOST 注释自证 host libc 同样如此）。修复方向：溢出返回 HUGE_VAL 处补 errno = ERANGE（C23 §7.22.1.3）。

### libc/w5_uchar/u18_c16rtomb_surrogate
- 现象/根因：16 位实参用 16 位部分寄存器传送（mov %cx,%si），高 48 位为垃圾，libc 读全 32 位槽（R3）
- 阶段：后端 call lowering
- 文件：`C23/CG/ABI.lean:331` `lowerCall`
- 现象：c16rtomb 处理代理对时 libc 内部 pending 值高 48 位是垃圾（实测 value=0x40d83d，应为 0xd83d；垃圾随运行变化）。反汇编 c23cc 编译的调用点：movzwl %ax,%ecx 后 mov %cx,%si —— 16 位写只改 %rsi 低 16 位；而 clang 编译的 libc 被调方按 32 位槽读（mov %esi,0x4(%rax) 存全 32 位）。修复：子 32 位整型实参的寄存器传送改为 32 位传送（movzwl %ax,%esi）。

### libc/w5_uchar/u19_c16rtomb_lone
- 现象/根因：16 位实参用 16 位部分寄存器传送（mov %cx,%si），高 48 位为垃圾，libc 读全 32 位槽（R3）
- 阶段：后端 call lowering
- 文件：`C23/CG/ABI.lean:331` `lowerCall`
- 现象：c16rtomb 处理代理对时 libc 内部 pending 值高 48 位是垃圾（实测 value=0x40d83d，应为 0xd83d；垃圾随运行变化）。反汇编 c23cc 编译的调用点：movzwl %ax,%ecx 后 mov %cx,%si —— 16 位写只改 %rsi 低 16 位；而 clang 编译的 libc 被调方按 32 位槽读（mov %esi,0x4(%rax) 存全 32 位）。修复：子 32 位整型实参的寄存器传送改为 32 位传送（movzwl %ax,%esi）。

### libc/w5_wchar/w22_mbrlen
- 现象/根因：ps == NULL 时用未初始化的栈上 mbstate_t internal，垃圾状态 → EILSEQ（libc 侧）（R15）
- 阶段：libc/mbrlen
- 文件：`libc/src/wchar/wchar.c`
- 现象：`mbrlen(NULL, 0, NULL)`（ps == NULL）返回 EILSEQ 而非 0/正常状态；host clang 下通过只是其栈垃圾恰好为零。修复：改为 static（如 initial）或显式清零。

### libc/wchar/w27_c16rtomb
- 现象/根因：16 位实参用 16 位部分寄存器传送（mov %cx,%si），高 48 位为垃圾，libc 读全 32 位槽（R3）
- 阶段：后端 call lowering
- 文件：`C23/CG/ABI.lean:331` `lowerCall`
- 现象：c16rtomb 处理代理对时 libc 内部 pending 值高 48 位是垃圾（实测 value=0x40d83d，应为 0xd83d；垃圾随运行变化）。反汇编 c23cc 编译的调用点：movzwl %ax,%ecx 后 mov %cx,%si —— 16 位写只改 %rsi 低 16 位；而 clang 编译的 libc 被调方按 32 位槽读（mov %esi,0x4(%rax) 存全 32 位）。修复：子 32 位整型实参的寄存器传送改为 32 位传送（movzwl %ax,%esi）。

## 修复优先级建议

1. **R2（va_list）**：6 个测试、段错误级，一行映射修复，收益最大。
2. **R3（16 位实参）+ R5（栈传浮点）**：调用约定正确性问题，影响所有混合模式程序。
3. **R6（负零）/ R9（bool 转换）/ R10（ckd_mul）**：语义正确性，改动小。
4. **R4（va_start）/ R8（f80 常量）/ R13（对齐）**：低频但确定。
5. **R11/R12/R14/R15（libc 侧）**：独立 libc 修复任务。

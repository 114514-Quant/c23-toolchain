# W4-TRI-LIBC 分诊报告：libc 测试运行期错误（c23cc 编译测试 + clang 编译的 libc）

- 对象：main@753c7ac（数据丢失后 Leader 恢复的 SNAP-6 树 + Wave-5 基础设施提交）
- 方法：每个测试用 `python3 scripts/run_tests.py --libc host --filter '<id>' -v` 复现，用 `./.lake/build/bin/c23cc --emit-ir`（IR 正确 → 后端问题；IR 错误 → 前端问题）与 `-S`（看汇编）定位，写出 ≤15 行最小复现程序。
- 结论：16 个测试归纳为 **7 个独立根因 R1–R7**。R1–R6 与上一轮结论一致（本轮在恢复后的树上重新逐一验证）；**R7 为本轮新增**：t63 实为**偶发失败**（上一轮单次运行得到 PASS 是假阴性）。

## 根因总表

| 根因 | 阶段 | 文件 | 一句话 |
|---|---|---|---|
| R1 | 前端 Sema | `C23/Sema/Expr.lean` `checkStrLit` | 宽字符串字面量元素大小被平方（4→16），数组长度按字节数计 |
| R2 | 多处 | `C23/IR/Interp.lean` + `C23/CG/ISelFloat.lean` | long double（f80）全程按 f64 近似，x87 槽搬运产出垃圾值 |
| R3 | 后端 regalloc | `C23/CG/RegAlloc.lean` `rewriteInstr` | 双目 SSE 指令两个溢出操作数重载进同一草稿寄存器 xmm15，`a op a` |
| R4 | 后端 floatConv | `C23/CG/ISelFloat.lean` | `sitofp i32→f32` 发 `cvtsi2sd`（f64）后 `movss` 取低 32 位，值变 0.0 |
| R5 | Sema | `C23/Sema/Expr.lean`（一元负号改写） | `-x` 改写为 `0 - x`，IEEE 下 `-0.0` 变 `+0.0` |
| R6 | libc | `libc/src/process/exit.c` `abort` | abort 以退出码 134 模拟信号死亡，未真正 raise SIGABRT |
| R7 | 后端帧布局 | `C23/CG/Frame.lean` | 槽对齐元数据正确（align 32）但 prologue 只保证 16 字节对齐 |

## 逐测试分诊

### libc/freestanding/t05_stddef_wchar
- 退出码 7：`sizeof(L"ab")` 错误。
- 文件：`C23/Sema/Expr.lean` `checkStrLit`（R1）
- 复现：
```c
#include <stddef.h>
int main(void) { return sizeof(L"ab") == 12 ? 0 : 1; }
```
- 期望 0，实际 1。实测 `sizeof(L"ab")==48`、`sizeof(L"a")==32`：元素大小被平方（4 字节 → 16 字节），数组长度按字节数（3 个元素）计。C23 §6.4.5/§6.5.3.4：`L"ab"` 是 `wchar_t[3]`，`sizeof` 应为 12。
- 修复方向：数组类型构造处元素大小用 `sizeof(wchar_t)` 一次，不要把字节数再当元素数乘元素大小。

### libc/freestanding/t40_float_mant_dig
- 退出码 9：`1.0L + 0x1p-63L > 1.0L` 不成立。
- 文件：`C23/IR/Interp.lean`、`C23/CG/ISelFloat.lean`（f80，R2）
- 复现：
```c
int main(void) { long double x = 1.0L, y = 0x1p-63L; return (x + y > x) ? 0 : 9; }
```
- 期望 0，实际 9。f80 尾数 64 位，2^-63 应可表示；实测按 f64 近似（f64 尾数 52 位，2^-63 舍回 1.0）。

### libc/freestanding/t44_float_true_min
- 退出码 10：`1.0L + 0x1p-64L != 1.0L` 不成立。同 R2。
- 复现：
```c
int main(void) { long double x = 1.0L; return (x + 0x1p-64L != 1.0L) ? 0 : 10; }
```

### libc/freestanding/t63_stdalign_alignas
- 退出码 0 或 7（**偶发**）：`alignas(32) char auto_buf[32]` 的运行期地址 `% 32` 有时非零。
- 文件：`C23/CG/Frame.lean`（R7，本轮新增）
- 复现：
```c
#include <stdint.h>
int main(void) {
  alignas(32) char auto_buf[32];
  return ((uintptr_t)&auto_buf[0]) % 32 == 0 ? 0 : 7;
}
```
- 同一二进制多次运行结果不同（0/7 交替；`setarch -R` 下恒为 7）：帧只保证 16 字节对齐，IR 槽虽标 align 32，prologue 未按 32 对齐排布/重对齐 rsp。上一轮单次运行得到 PASS 是假阴性。
- 修复方向：帧布局支持 >16 对齐（按最大槽对齐排布帧或动态 `and $-32, %rsp`）。

### libc/freestanding/t43_float_epsilon
- 退出码 5：`FLT_EPSILON / 2 != 1.0f` 中整数字面量 `2` 的 f32 转换错误。
- 文件：`C23/CG/ISelFloat.lean`（`floatConv` → `intToFloatS`，R4）
- 复现：
```c
int main(void) { float x = 2; return x == 2.0f ? 0 : 1; }
```
- 期望 0，实际 1。`sitofp i32→f32` 发 `cvtsi2sdq`（f64）再 `movss` 取低 32 位，f64 位型 0x4000000000000000 的低 32 位是 0 → 值变 0.0f。应发 `cvtsi2ss`。

### libc/printf/t0201_f_basic
- 退出码 6：`%.10f` 打印 `1.0/8.0` 得到 `1.0000000000`。
- 文件：`C23/CG/RegAlloc.lean` `rewriteInstr`（R3）
- 复现（汇编级）：对 `snprintf(b, sizeof b, "%.10f", 1.0 / 8.0)`，`c23cc -S` 生成：
```asm
movsd -552(%rbp), %xmm15
movsd -560(%rbp), %xmm15
divsd %xmm15, %xmm15
```
- 两个操作数都被重载进 xmm15，`divsd %xmm15, %xmm15` = 1.0/1.0。一条指令的多个溢出浮点操作数复用同一个草稿寄存器；应为每个操作数分配不同草稿寄存器。

### libc/printf/t0205_a
- 退出码 8：`%a` 打印 `-1.0` 得到 `0x0p+0`（应为 `-0x1p+0`）。
- 文件：`C23/CG/RegAlloc.lean`（R3）+ `C23/Sema/Expr.lean`（R5）共同作用
- 复现（汇编级）：`-1.0` 被前端改写为 `0 - 1.0`，后端生成：
```asm
movsd -272(%rbp), %xmm15
movsd -336(%rbp), %xmm15
subsd %xmm15, %xmm15
```
- 同 R3：两个操作数重载进同一 xmm15，`subsd %xmm15, %xmm15` = 0.0。R3 修复后此测试应转好（`0 - 1.0` = -1.0 正确）。

### libc/printf/t0207_negzero
- 退出码 1：`snprintf(b, sizeof b, "%f", nz)`（nz = -0.0）打印 `0.000000`，无负号。
- 文件：`Sema/Expr.lean` `checkUnary`（R5）
- 复现：
```c
#include <stdio.h>
int main(void) { double nz = -0.0; printf("%f\n", nz); return 1.0/nz < 0 ? 0 : 1; }
```
- 期望 `-0.000000`，实际 `0.000000`。`-0.0` 被改写为 `0 - 0.0`，IEEE 下 `+0.0 - +0.0 = +0.0`，负零丢失。C23 §6.5.3.3：一元 `-` 对浮点是 `fneg`（翻转符号位），不是 `0 - x`。应发 IR `fneg`。

### libc/printf/t0204_g
- 退出码 5：`snprintf(b, sizeof b, "%g %g", 0.0, -0.0)` 第二个 `%g` 打印 `0`，无负号（glibc 打 `-0`）。同 R5（`-0.0` → `0 - 0.0` → +0.0）。

### libc/printf/t0208_longdouble
- 退出码 1：`snprintf(b, sizeof b, "%Lf", 1.5L)` 打印 `-2.000000`（应为 `1.500000`）。
- 文件：`C23/IR/Interp.lean` + `C23/CG/ISelFloat.lean`（f80，R2）
- f80 未真正实现：解释器与后端都按 f64 近似，x87 槽搬运路径产出垃圾值。同 R2。

### libc/scanf/sscan_float
- 退出码 12：`sscanf("inf", "%lf", &d)` 后 `d <= 1e308` 为真。
- 文件：后端 regalloc（R3）
- 复现：
```c
#include <stdio.h>
int main(void) { double d = 0; sscanf("inf", "%lf", &d); return d <= 1e308 ? 1 : 0; }
```
- 实测 d 确实是 inf（打印 `d=inf`），但 `d <= 1e308` 求值为真。汇编：
```asm
movsd -24(%rbp), %xmm15
movsd -40(%rbp), %xmm15
ucomisd %xmm15, %xmm15
setae %rax
```
- 同 R3：比较的两个操作数都重载进 xmm15，`ucomisd %xmm15, %xmm15` 变成 `inf <= inf` = 真。

### libc/scanf/sscan_float_len
- 退出码 3：`sscanf("3.5", "%Lf", &ld)` 失败（前两个 `%f`/`%lf` 用例通过）。
- 文件：`C23/IR/Interp.lean` + `C23/CG/ISelFloat.lean`（f80，R2）
- `%Lf`（long double）路径依赖 f80 实现，同 R2。

### libc/stdlib_conv/strfromd_basic
- 退出码 2：`strfromd(b, 64, "%f", -0.25)` 得到 `0.000000`（应为 `-0.250000`）。
- 文件：后端 regalloc（R3）
- 复现（汇编级）：`-0.25` 被前端改写为 `0 - 0.25`，后端：
```asm
movsd -88(%rbp), %xmm15
movsd -128(%rbp), %xmm15
subsd %xmm15, %xmm15
```
- 同 R3：`subsd %xmm15, %xmm15` = 0.0，strfromd 收到 +0.0。

### libc/stdlib_conv/strfromd_more
- 退出码 2：`strfromd(b, 64, "%f", -0.0)` 得到 `0.000000`（应为 `-0.000000`）。同 R5（一元负号）。

### libc/stdlib_conv/strfromf_strfroml
- 退出状态 3：`strfroml(b, 64, "%f", 1.5L)` 失败（strfromf 用例通过）。
- 文件：`C23/IR/Interp.lean` + `C23/CG/ISelFloat.lean`（f80，R2）
- long double 参数路径，同 R2。

### libc/stdlib_mem/t_abort_no_handlers
- 运行期错误：runner 观察到退出码 134，期望信号死亡（-6 / SIGABRT）。
- 文件：libc/src/process/exit.c（R6）
- 复现：
```c
#include <stdlib.h>
static void bad(void) { _Exit(0); }
int main(void) { atexit(bad); abort(); return 2; }
```
- 期望：abort 使进程死于 SIGABRT（runner 观察 -6），atexit 处理器不运行。实际：`abort()` 在默认 disposition 下跳过 raise，直接 `_Exit(134)`，runner 观察到 134。

## 汇总：按文件

| 文件 | 根因 | 测试 |
|---|---|---|
| `libc/src/process/exit.c` | R6 | t_abort_no_handlers |
| `CG/Frame.lean` | R7 | t63 |
| `CG/ISelFloat.lean`（floatConv） | R4 | t43 |
| `CG/ISelFloat.lean` + `IR/Interp.lean`（f80） | R2 | t40, t44, t0208, sscan_float_len, strfromf_strfroml |
| `CG/RegAlloc.lean`（rewriteInstr） | R3 | t0201, t0205, sscan_float, strfromd_basic |
| `Sema/Expr.lean`（checkUnary） | R5 | t0207, t0204, strfromd_more |
| `Sema/Expr.lean`（checkStrLit） | R1 | t05 |

## 修复优先级建议（供 Leader 排任务）

1. **R3（RegAlloc xmm15 复用）**：一处修复救活 4 个测试（t0201、t0205、sscan_float、strfromd_basic），且是纯后端局部改动，风险最小、收益最大。
2. **R5（一元负号改写）**：一处修复救活 3 个测试（t0207、t0204、strfromd_more），改动集中在 Sema 一元负号 → 发 `fneg`。
3. **R4（sitofp i32→f32 发 cvtsi2sd）**：单点修复 t43。
4. **R2（f80）**：影响 5 个测试，但工作量最大（解释器 + 后端 + x87 槽搬运），需要 Leader 决策「真实现 x87」还是「规范锁定 f64 语义」。
5. **R6（abort）**：libc 侧单点修复（abort 应真正 raise SIGABRT 死于信号，而不是 _Exit(134)）。

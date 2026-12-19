# W4-TRI-MISC 分诊报告：其它运行期错误（指针、声明、初始化、语句、结构体、程序）

环境：SNAP-6 恢复后的 main（`753c7ac`），混合模式 `python3 scripts/run_tests.py --libc host`（c23cc 编译测试程序、链接 `build/hostroot` 里 clang 编译的 libc）。8/8 全部复现。本任务只做根因分析，不改编译器代码。

---

### lang/c23decl/typeof-qual-neg

- 阶段：Sema（负向测试，缺诊断）
- 文件：`C23/Sema/Expr.lean`（`checkAssign`，约 188–197 行）
- 复现：
```c
int main(void) {
  const int ci = 5;
  typeof(ci) x = 6;
  x = 7;          /* 应报错：x 的类型是 const int */
  return 0;
}
```
- 期望：按 C23 6.5.16.2p3（左操作数带 const 限定 → 约束违反）报诊断；实际：`-fsyntax-only` 无任何诊断，编译通过（测试期望 compile-fail，故 FAIL："compiled successfully but a diagnostic was required"）。
- 原因：`typeof(v)` 保留限定符（`C23/Sema/Decl.lean:129-133`，`unq` 为 false 时返回 `te.ty` 原样），所以 `x` 是 `const int`。但 `checkAssign` 只检查 `lhs.isLvalue` 和数组/函数类型，从不检查左值的 const 限定，对 const 对象的赋值被静默接受。直接写 `const int ci = 5; ci = 6;` 同样被接受（已单独验证），说明这不是 typeof 特有的问题，而是赋值检查整体缺少限定符诊断；应由 `C23/Sema/Expr.lean` 的 `checkAssign` 在左值带 `quals.const`（且非常量初始化上下文）时报错。

### lang/decl/t41_vla_basic

- 阶段：Sema/Decl + IR 下降（VLA）
- 文件：`C23/Sema/Decl.lean`（`applyDerived`/`newLocal`）+ `C23/IR` 下降回退
- 复现：
```c
#include <stdio.h>
int main(void) {
  int n = 5;
  int v[n];
  for (int i = 0; i < n; i++) v[i] = i + 1;
  printf("n=%d v4=%d\n", n, v[4]);
  return 0;
}
```
- 期望：`n=5 v4=5`；实际：`n=3 v4=0`（原测试输出 `3 0 6`，期望 `5 5 15`）。
- 原因：VLA 的大小表达式在声明处理（`applyDerived`/`newLocal`）中被丢弃，`int v[n]` 退化为固定 8 字节槽位（IR：`$slot1: size 8 align 4`）。循环写入 `v[0..4]` 越过 8 字节槽位，破坏相邻槽位（`n` 被改写成 3），`v[4]` 读到 0。IR 中完全没有按 `n` 计算的分配/栈调整指令。

### lang/c23decl/typeof-qual-neg（负向诊断归属补充）

见上文同名小节：诊断应由 `C23/Sema/Expr.lean` 的 `checkAssign` 报出（引用 C23 6.5.16.2p3）。

### lang/expr_ptr/cmp_loop

- 阶段：IR 下降（指针 − 整数）
- 文件：`C23/IR/LowerExpr.lean`（`lowerPtrAdd`，约 302–317 行）
- 复现：
```c
#include <stdio.h>
int main(void) {
  int a[6] = {1,2,3,4,5,6};
  int *end = a + 6;
  int *q = end - 1;
  int cnt = 0;
  while (q >= a) { cnt++; q--; }
  printf("%d\n", cnt);
  return 0;
}
```
- 期望：`6`；实际：死循环（测试 TIMEOUT）。
- 原因：`p - i` 的下降把 sub 的两个操作数写反。`lowerPtrAdd` 里 `emit (bin d .sub .i64 (.reg off) pa)`（`LowerExpr.lean:314`）生成 `off - pa`，即 `i*4 - p` 而不是 `p - i*4`。IR 证据：`%5 = mul i64 %4, 4; %6 = sub i64 %5, %3`（%3 是指针）。得到的 `q` 是垃圾地址，`q >= a` 永远为真 → 死循环。正向 `p + i` 不受影响（加法交换）。

### lang/expr_ptr/walk_sum

- 同 lang/expr_ptr/cmp_loop（同一根因：`lowerPtrAdd` 的 `p - i` 操作数顺序颠倒）。测试里的反向指针遍历 `q = end - 1; while (q >= a) q--;` 死循环导致 TIMEOUT。

### lang/init/compound_static

- 阶段：Sema（复合字面量存储期）
- 文件：`C23/Sema/Expr.lean`（`checkCompoundLit`，约 436–455 行）
- 复现：
```c
#include <stdio.h>
int *cnt(void) {
  static int *p = 0;
  int *q = (static int[]){0};
  if (!p) p = q;
  (*q)++;
  return p;
}
int main(void) { cnt(); cnt(); printf("%d\n", *cnt()); return 0; }
```
- 期望：`4`（C23 6.7.10 / N3038：块作用域 static 复合字面量具有静态存储期，只初始化一次）；实际：`1`。
- 原因：`checkCompoundLit` 开头 `let _ := storage` 把复合字面量的存储类说明符直接丢弃，块作用域一律走 `newLocal`（自动对象），每次调用都在同一栈槽重新初始化为 0，`(*q)++` 三次后仍是 1。static 复合字面量应像文件作用域分支那样落到静态存储（`addGlobal`/静态初始化），而不是 `newLocal`。

### lang/stmt/if_cond

- 阶段：后端寄存器分配 / 溢出
- 文件：`C23/CG/RegAlloc.lean`（xmm15 是唯一的 XMM 溢出 scratch，约 26–35 行）
- 复现：
```c
#include <stdio.h>
int main(void) {
  if (0.0) printf("no\n");
  if (0.5) printf("yes\n");
  return 0;
}
```
- 期望：`yes`；实际：无输出（原测试缺 `yes` 一行）。
- 原因：当 f64 比较的两个操作数都被溢出到栈时，后端把两个操作数先后装入同一个溢出 scratch 寄存器 xmm15。汇编证据：`movsd -16(%rbp), %xmm15; movsd -24(%rbp), %xmm15; ucomisd %xmm15, %xmm15` —— 第二个 load 覆盖第一个，比较变成"自己和自己比"，0.0 == 0.0 → 相等 → 走 else。第一个 `if (0.0)` 之后，后续所有双操作数都溢出的 f64 比较结果都错。需要为双操作数指令的溢出处理分配两个不同的 scratch（或先物化一个操作数）。

### lang/struct/s05_long_double

- 阶段：后端 f80 常量物化
- 文件：`C23/CG/ISelFloat.lean`（`f80Push`/`bitsToSlot8`，约 98–112 行）
- 复现：
```c
#include <stdio.h>
struct LD1 { char c; long double ld; };
int main(void) {
  struct LD1 v = { 'a', 3 };
  printf("%d\n", (int)(v.ld == 3.0L));
  return 0;
}
```
- 期望：`1`；实际：`0`（原测试输出 `32 97 0`，期望 `32 97 1`）。
- 原因：f80 常量按"取 80 位模式的低 64 位、按 f64 物化"实现（`f80Push` 的 `bits := b % 2^64`）。3.0L 的 80 位模式是 `0x4002C000000000000000`，低 64 位 `0xC000000000000000` 按 f64 解释是 **-2.0**。汇编证据：`movabsq $13835058055282163712, %rax`（= 0xC000000000000000）后 `fldl`，`v.ld`（正确的 3.0，经 `fildll`/`fstpt` 写入）与该常量 `fucomip` 不相等 → 0。f80 常量必须按 10 字节（16 字节槽）物化完整 80 位模式，而不是截断成 f64 位型。

---

## 按文件汇总

| 文件 | 测试 | 根因 |
|---|---|---|
| `C23/Sema/Expr.lean`（checkAssign） | `lang/c23decl/typeof-qual-neg` | 赋值不诊断 const 限定左值（C23 6.5.16.2p3） |
| `C23/Sema/Decl.lean`（applyDerived/newLocal）+ IR 下降 | `lang/decl/t41_vla_basic` | VLA 大小表达式被丢弃，退化为固定 8 字节槽 |
| `C23/IR/LowerExpr.lean`（lowerPtrAdd:314） | `lang/expr_ptr/cmp_loop`、`lang/expr_ptr/walk_sum` | `p - i` 下降成 `i*4 - p`，操作数颠倒 |
| `Sema`（checkCompoundLit，C23/Sema/Expr.lean:436-455） | `lang/init/compound_static` | 块作用域 static 复合字面量存储类被丢弃，退化为自动对象 |
| `C23/CG/RegAlloc.lean`（xmm15 溢出 scratch） | `lang/stmt/if_cond` | 双溢出 f64 操作数共用一个 scratch，比较变成自己比自己 |
| `C23/CG/ISelFloat.lean`（f80Push/bitsToSlot8） | `lang/struct/s05_long_double` | f80 常量取 80 位模式低 64 位按 f64 物化（3.0L → -2.0） |
| `C23/Sema/Decl.lean`（数组维度推导）+ IR 回退 | `programs/algo/gcd_lcm` | `int pairs[][2]` 外层维度未从初始化器推导（C23 6.7.10p3），类型不完整 → 8 字节回退槽，越界写 SIGSEGV（与 VLA 同根因家族） |

备注：`programs/algo/gcd_lcm` 的最小复现是 `int pairs[][2] = {{1,2},{3,4},{5,6}};` 后按 `pairs[2][1]` 寻址（IR 显示 `$slot0: size 8`、行距 8、越界 store/load），单独运行即 SIGSEGV（exit -11）。

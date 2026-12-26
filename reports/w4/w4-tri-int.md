# W4-TRI-INT 分诊报告：整数 / 位精确整数 / 算术运行期错误（15 个测试）

SNAP-5 集成（混合模式：c23cc 编译测试、链接 clang 编译的 libc）中下列 15 个测试失败。
本文只做根因分析，不改编译器代码。每个测试给出最小复现程序（≤ 15 行）、期望与实际输出、
负责的阶段与文件。末尾附按文件汇总表。

> **复验基线**：本报告在 main@e6f8ccf 上复验。SNAP-5 之后 main 已合入多轮修复
> （含 W4-REGALLOC 0883b97 等），原 15 个失败中 **4 个已修复**（bitint_sizeof_expr、
> arith_11_float、asg_02_conv、cst_02_float，见各小节），其余 **11 个仍失败**，
> 全部复现程序均在 e6f8ccf 上重新运行核实。

## 根因总览

原 15 个失败收敛为 5 个独立根因：

1. **`_BitInt(n)` 运算结果按容器宽度回绕，缺 `and (2^N-1)` 掩码**（8 个测试，`C23/IR/LowerExpr.lean`）。
   IR 标量类型只有 i8/i16/i32/i64（`C23/IR/LowerMonad.lean` 的 `irTyOf` 按字节大小映射，
   `_BitInt(13)`→i16、`_BitInt(1)`→i8、`_BitInt(20)`→i32），位宽 N 在 IR 边界丢失。
   于是窄 `_BitInt` 的转换（`trunc i32 to i16`）、`~`、`<<`、`++`/`--`、复合赋值的结果都按
   容器宽度回绕，没有 `and (2^N-1)`。**仍失败（8/8）。**
2. **`sizeof(-a)` 把 `_BitInt` 提升为 int**（1 个测试，`C23/Sema/Expr.lean` `checkUnary`）：
   `-x` 被改写为 `0(int) - x`，通常算术转换把 `_BitInt` 拓宽成 int，`sizeof(-a)` 得 4 而非 2。
   **已修复**（e6f8ccf 上 `sizeof(-a)` = 2，测试 PASS）。
3. **整数提升后条件表达式同类型分支跳过提升**（1 个测试，`C23/Sema/Expr.lean` `condResultType`）：
   两分支类型相同时直接返回该类型，没有先做整数提升（§6.5.15）。**仍失败。**
4. **到 `_Bool` 的转换按 8 位截断而非归一化**（2 个测试，`C23/Sema/ExprOps.lean` `convertCast`）：
   cast 到 `_Bool` 走了通用 `intToInt` 截断（`trunc i32 to i8`），没有走 `!= 0` 归一化
   （§6.3.1.2）；正确的 `.toBool`/`boolOf` 路径存在但被绕过。**仍失败（2/2）。**
5. **浮点指令两个溢出操作数共用同一个暂存寄存器 xmm15**（3 个测试，`C23/CG/RegAlloc.lean`
   `rewriteInstr`）：第二个 `movsd` 覆盖第一个，`subsd %xmm15,%xmm15` 实际按 `b - b` 计算。
   IR 本身正确，纯后端寄存器分配问题。**已修复**（W4-REGALLOC 0883b97，e6f8ccf 上 3/3 PASS）。

---

## 仍失败的 11 个测试

### lang/bitint_enum/bitint_bitops

阶段：IR 下降 / 后端（位宽丢失）
文件：`C23/IR/LowerExpr.lean`（配合 `C23/IR/LowerMonad.lean` 的 `irTyOf`）
复现：

```c
#include <stdio.h>
int main(void) {
  unsigned _BitInt(20) u = 0x12345uwb;  /* 74565 */
  printf("%u\n", (unsigned)(~u));       /* 期望 974010，实际 4294892730 */
  printf("%u\n", (unsigned)(u << 4));   /* 期望 144464，实际 1193040 */
  return 0;
}
```

原因：`~u` 与 `u << 4` 在 i32 容器里计算后没有 `and 0xFFFFF`（2^20-1）。
`~74565` 按 32 位得 4294892730，按 20 位应为 974010；
`74565 << 4 = 1193040` 超出 20 位，应回绕为 144464。同根因 1。

### lang/bitint_enum/bitint_cast_chain

阶段：IR 下降（转换截断粒度）
文件：`C23/IR/LowerExpr.lean`（`emitConv`）
复现：

```c
#include <stdio.h>
int main(void) {
  unsigned _BitInt(64) m = 18446744073709551615uwb;
  printf("%u\n", (unsigned)(unsigned _BitInt(13))m); /* 期望 8191，实际 65535 */
  return 0;
}
```

原因：到 `unsigned _BitInt(13)` 的转换生成了 `trunc i64 to i16`（截到 16 位容器），
应截到 13 位（或截到容器后 `and 8191`）。同根因 1。

### lang/bitint_enum/bitint_cond

阶段：Sema 声明转换 / IR 下降
文件：`C23/IR/LowerExpr.lean`（`emitConv`；Sema 侧 `C23/Sema/ExprOps.lean` `convertInt`）
复现：

```c
#include <stdio.h>
int main(void) {
  unsigned _BitInt(13) w = 100000;  /* 期望 100000 mod 8192 = 1936 */
  printf("%u\n", (unsigned)w);      /* 实际 34464 */
  return 0;
}
```

原因：初始化/赋值转换到窄 `_BitInt` 按容器 i16 截断，缺 `and 8191`。同根因 1。

### lang/bitint_enum/bitint_convert

阶段：IR 下降（转换截断粒度）
文件：`C23/IR/LowerExpr.lean`（`emitConv`）
复现：

```c
#include <stdio.h>
int main(void) {
  printf("%u\n", (unsigned)(unsigned _BitInt(13))100000); /* 期望 1936，实际 34464 */
  printf("%u\n", (unsigned)(unsigned _BitInt(13))-1);     /* 期望 8191，实际 65535 */
  printf("%u %u %u\n", (unsigned)(unsigned _BitInt(1))1,
         (unsigned)(unsigned _BitInt(1))2, (unsigned)(unsigned _BitInt(1))3); /* 期望 1 0 1，实际 1 2 3 */
  return 0;
}
```

原因：同根因 1。`_BitInt(13)` 截到 i16（34464 = 100000 mod 65536；65535 = -1 mod 65536）；
`_BitInt(1)` 完全没有截断（i8 容器里 2、3 不为 0）。实测 IR：
`%0 = trunc i32 100000 to i16`。

### lang/bitint_enum/bitint_incdec

阶段：IR 下降（++/-- 回绕）
文件：`C23/IR/LowerExpr.lean`
复现：

```c
#include <stdio.h>
int main(void) {
  unsigned _BitInt(10) u = 1023;
  printf("%u\n", (unsigned)u++);  /* 期望 1023，之后 u 回绕为 0；实际 u 变 1024 */
  printf("%u\n", (unsigned)u);    /* 期望 0，实际 1024 */
  return 0;
}
```

实际输出：`1023, 1024, 1025, 1025, 1024, 1023`；期望：`1023, 0, 1, 1, 0, 1023`。
原因：`++`/`--` 在 i16 容器里加减 1，结果没有 `and 1023`（2^10-1）。同根因 1。

### lang/bitint_enum/bitint_struct_array

阶段：IR 下降（++/-- 回绕）
文件：`C23/IR/LowerExpr.lean`
复现：

```c
#include <stdio.h>
struct S { unsigned _BitInt(13) a; };
int main(void) {
  struct S s; s.a = 8191;
  s.a++;
  printf("%u\n", (unsigned)s.a);
  return 0;
}
```

原因：结构体成员的 `++` 同样在 i16 容器里加 1，没有 `and 8191`。同根因 1
（与 bitint_incdec 同一机制，只是操作数是成员）。

### lang/bitint_enum/bitint_u13_nopromote

阶段：IR 下降（++/--、复合赋值、移位回绕）
文件：`C23/IR/LowerExpr.lean`
复现：

```c
#include <stdio.h>
int main(void) {
  unsigned _BitInt(13) u = 8191;
  u++; printf("%u\n", (unsigned)u);   /* 期望 0，实际 8192 */
  u = 0; u--; printf("%u\n", (unsigned)u);  /* 期望 8191，实际 65535 */
  u = 8191; printf("%u\n", (unsigned)(u << 1)); /* 期望 8190，实际 16382 */
  return 0;
}
```

原因：同根因 1。`++`/`--`/`+=`/`-=`/`<<` 都在 i16 容器里算，结果缺 `and 8191`。
注意 `_BitInt(13)` 不发生整数提升（Sema 侧是对的，`_Generic` 与 `sizeof` 都通过），
问题只在 IR 下降的回绕。

### lang/bitint_enum/bitint_width1

阶段：IR 下降（位宽 1 的回绕）
文件：`C23/IR/LowerExpr.lean`
复现：

```c
#include <stdio.h>
int main(void) {
  unsigned _BitInt(1) x = 1uwb;
  printf("%u\n", (unsigned)(x + 1uwb));  /* 期望 0（1+1 mod 2），实际 2 */
  return 0;
}
```

原因：同根因 1 的极端情形。`_BitInt(1)` 落在 i8 里，`+`、`~`、`++` 的结果
没有 `and 1`。`~1` 在 i8 里得 254，在 1 位里应为 0。

## 根因 3：条件表达式同类型分支跳过整数提升

### lang/types_int/ternary_promote_run

阶段：Sema（条件表达式结果类型）
文件：`C23/Sema/Expr.lean` `condResultType`
复现：

```c
#include <stdio.h>
int main(void) {
  char c = 1;
  printf("%d\n", (int)sizeof(1 ? c : (char)2)); /* 期望 4，实际 1 */
  short s = 2;
  printf("%d\n", (int)sizeof(1 ? s : (short)3)); /* 期望 4，实际 2 */
  return 0;
}
```

值本身正确（`1 ? c : 2` 得 1），只有类型（`sizeof`）错。

## 根因 4：到 `_Bool` 的转换按 8 位截断而非归一化

### lang/types_int/bool_conv_run

阶段：Sema（到 `_Bool` 的转换归一化）
文件：`C23/Sema/ExprOps.lean` `convertCast` / `convertInt`
复现：

```c
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)(bool)-2);       /* 期望 1，实际 254 */
  printf("%d\n", (int)(bool)(char)'a'); /* 期望 1，实际 97 */
  printf("%d\n", (int)(bool)"a");      /* 期望 1，实际 36（地址低 8 位） */
  return 0;
}
```

原因：同 cst_01_int。到 `_Bool` 的转换（初始化、cast、赋值）都经
`convertInt` 的 `intToInt` 截断到 i8，没有 `!= 0` 归一化（§6.3.1.2）。
实测 IR：`%1 = trunc i32 %0 to i8`。

### lang/expr_arith/cst_01_int

阶段：Sema（cast 到 _Bool 的归一化）
文件：`C23/Sema/ExprOps.lean` `convertCast` / `convertInt`
复现：

```c
#include <stdio.h>
#include <stdbool.h>
int main(void) {
  printf("%d\n", (int)(bool)3);  /* 期望 1，实际 3 */
  return 0;
}
```

原因：`(bool)3` 走了 `convertCast` → `convertInt` → `mkCast .intToInt`（bool 是整数类型，
落入 int→int 分支），IR 下降成 `trunc i32 to i8; zext i8 to i32`，得 3。
应走 `!= 0` 归一化（§6.3.1.2）：`zext (icmp ne 3, 0)` = 1。正确路径
（`toBoolOf` → `.toBool` → `boolOf`）存在但 cast 路径没有使用。

---

## 已修复的 4 个测试（SNAP-5 时失败，e6f8ccf 上复验通过）

### lang/bitint_enum/bitint_sizeof_expr

原根因 2（`sizeof(-a)` 把 `_BitInt` 提升为 int，`C23/Sema/Expr.lean` `checkUnary`）。
e6f8ccf 上实测 `sizeof(-a)` = 2，测试 PASS。已由后续 Sema 修复解决。

### lang/expr_arith/arith_11_float

原根因 5（XMM 溢出双操作数共用 xmm15，`C23/CG/RegAlloc.lean` `rewriteInstr`）。
已由 **W4-REGALLOC（0883b97）** 修复：溢出恢复改用两个暂存寄存器。
e6f8ccf 上实测 `(int)(2.5*1.5)`=3、`(int)(-2.5)`=-2、`(int)(-3.99)`=-3，全部正确。

### lang/expr_arith/asg_02_conv

同 lang/arith_11_float（根因 5，W4-REGALLOC 修复，e6f8ccf 上 PASS）。

### lang/expr_arith/cst_02_float

同 lang/arith_11_float（根因 5，W4-REGALLOC 修复，e6f8ccf 上 PASS）。

原根因 5（XMM 溢出双操作数共用 xmm15，`C23/CG/RegAlloc.lean` `rewriteInstr`）。
已由 **W4-REGALLOC（0883b97）** 修复：溢出恢复改用两个暂存寄存器。
e6f8ccf 上实测 `(int)(2.5*1.5)`=3、`(int)(-2.5)`=-2、`(int)(-3.99)`=-3，全部正确。

## 按文件汇总（仍失败的 11 个）

| 文件 | 根因 | 测试 | 数量 |
|---|---|---|---|
| `C23/IR/LowerExpr.lean`（含 `LowerMonad.lean` `irTyOf` 的位宽丢失） | 1 | bitint_bitops, bitint_cast_chain, bitint_cond, bitint_convert, bitint_incdec, bitint_struct_array, bitint_u13_nopromote, bitint_width1 | 8 |
| `C23/Sema/Expr.lean` `condResultType` | 3 | ternary_promote_run | 1 |
| `C23/Sema/ExprOps.lean` `convertCast`/`convertInt` | 4 | bool_conv_run, cst_01_int | 2 |

已修复：`C23/Sema/Expr.lean` `checkUnary`（根因 2，1 个）；
`C23/CG/RegAlloc.lean` `rewriteInstr`（根因 5，3 个，W4-REGALLOC）。

## 修复优先级建议

1. **根因 1（LowerExpr 位宽）**：8 个测试，全部 `_BitInt` 失败都源于此。
   可选方案：(a) IR 携带位宽（iN 类型）；(b) 在每次窄化运算（trunc/位运算/移位/自增减）
   后补 `and (2^N-1)`。方案 (b) 改动面小。
2. **根因 4（_Bool 归一化）**：2 个测试，改动面小（到 `_Bool` 的转换走 `toBoolOf`）。
3. **根因 3（condResultType）**：1 个测试，条件表达式结果类型先做整数提升。

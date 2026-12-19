# W4-TRI-FLOAT：浮点运行期错误分诊报告

- **基线**：`main@b2c9431`（SNAP-5 之后的最新 main），混合模式 `python3 scripts/run_tests.py --libc host`（c23cc 编译测试程序 + `build/hostroot` 里 clang 编译的 libc，先 `python3 scripts/build_libc.py --cc host`）。
- **方法**：对每个测试用 `--filter '^<id>$' -v` 复现；`--emit-ir` 看 IR、`-S` 看汇编、最小复现程序（≤15 行）定位阶段；类型名/构造子名均用 `grep -n` / `sed -n` 从源文件读出。
- **结论**：SNAP-5 的 22 个浮点运行期失败中，**15 个已在 main 上通过**（SNAP-5 之后的修复轮次解决，主要是 `0883b97` W4-REGALLOC 修复了原根因 A「XMM 双溢出操作数互相覆盖」，以及 `9420b97` W4-SOPS、W4-LEXPR 等语义修复），**仍有 7 个失败，归为 2 个独立根因**：

| 根因 | 一句话 | 负责文件 | 涉及测试 |
|---|---|---|---|
| **F** | f80（long double）常量按「低 64 位」物化并用 `fldl`（f64）加载，高 16 位（符号+指数）被丢弃 | `C23/CG/ISelFloat.lean`（`f80Push`） | 4 个 ld_* + d_literal + d_arith_uac |
| **G** | 汇编器把 `cvtsi2sd`（无后缀）误判为 cvtsi2ss（F3 前缀），且 cvt 系列宽度只从助记符后缀推断、忽略 64 位目标寄存器（丢 REX.W） | `C23/Asm/Parse.lean`（`cvtOpOf`/`cvtWidth`）→ `C23/Asm/EncodeSSE.lean` | 1 个（asm/fp03） |

---

## 仍然失败的 7 个测试

### asm/fp03_sse_conv

- **阶段**：后端 · 汇编文本解析/编码（`cvtsi2sd` / `cvttsd2si` 两条指令编错）。
- **文件**：`C23/Asm/Parse.lean`（`cvtOpOf` :478、`cvtWidth` :514）与 `C23/Asm/EncodeSSE.lean` :153-156、:159-162（`rexW` 由解析出的宽度决定）。
- **证据**（最小复现 `fp03min.c` + `tests/c/asm/aux/fp03.s`，`c23cc --sysroot=build/hostroot fp03min.c fp03.s`，`objdump -d`）：

```c
#include <stdio.h>
extern long asm_i2d2i(int x);
extern long asm_d2i(double d);
int main(void) {
  printf("%ld\n", asm_i2d2i(21));   /* 期望 42 */
  printf("%ld\n", asm_d2i(-7.5));   /* 期望 -7 */
  return 0;
}
```

  实际输出 `0` 和 `4294967289`。反汇编显示 `asm_i2d2i` 里：
  - `cvtsi2sd %edi,%xmm0` 被编成 `F3 0F 2A C7`（**cvtsi2ss**，单精度）——`C23/Asm/Parse.lean` 的 `cvtOpOf` 对无后缀的 `cvtsi2sd` 走了 `w != w64 → cvtsi2ss` 分支（`cvtWidth` 对无后缀助记符默认 `w32`，`splitSuf "cvtsi2sd"` 因尾字符 `d` 不是宽度后缀而返回 none）。随后 `addsd` 把它当 f64 用，得到垃圾，`cvttsd2si` 截断为 0。
  - `cvttsd2si %xmm0,%rax` 被编成 `F2 0F 2C C0`（**32 位目标** `%eax`，缺 REX.W `48`）——`cvtWidth` 只看助记符后缀（`cvttsd2si` 无后缀 → w32），不看目标寄存器宽度；`-7` 截断成 `%eax=0xFFFFFFF9`，零扩展到 `%rax` 得 4294967289。
- **期望**：`cvtsi2sd`（reg 源）→ `F2 0F 2A`；64 位 GPR 目标的 `cvttsd2si` → `F2 48 0F 2C`。C23 依据：§6.3.1.4/§6.3.1.8（浮点↔整数转换语义），此处是汇编器编码错误而非语义问题。
- **原因**：`cvtOpOf` 用「尾字符是否为宽度后缀」猜测助记符，把 `cvtsi2sd` 的 `d`（属于助记符本身）误当宽度；`cvtWidth` 对 cvt 系列完全忽略操作数寄存器宽度。修复方向：`cvtsi2sd`/`cvtsi2ss` 按完整助记符名选 op（后缀仅决定 REX.W/源宽度），cvt*2si 的宽度取目标 GPR 宽度。

### lang/types_float/ld_size

- **阶段**：后端 · f80 常量物化（根因 F）。
- **文件**：`C23/CG/ISelFloat.lean`（`f80Push` :103-111，`bitsToSlot8` :94）。
- **证据**（最小复现）：

```c
#include <stdio.h>
int main(void) {
  long double x = 1.0L;
  printf("%d\n", (int)(x > 0.5L));   /* 期望 1，实际 0 */
  printf("%d\n", (int)(x == 1.0));   /* 期望 1，实际 0 */
  return 0;
}
```

  `--emit-ir` 显示 IR 正确：`store f80 0x3fff8000000000000000`；`-S` 显示后端把它编成
  `movabsq $9223372036854775808, %rax; movq %rax,-40(%rbp); fldl -40(%rbp); fstpt -16(%rbp)`——
  只取 f80 位型（`0x3fff8000000000000000`）的**低 64 位** `0x8000000000000000` 存进 8 字节槽，再用 `fldl`（f64 加载）读出：1.0L 变成 **-0.0**。`x > 0.5L`、`x == 1.0` 全部为假。
- **原因**：`f80Push` 对常量走 `bits % 2^64`（丢高 16 位）+ `fldl` 路径。修复方向：把 f80 常量按完整 10 字节位型（低 8 字节 + 高 2 字节）存入 16 字节槽，用 `fldt`（10 字节）加载；或至少按 f80→f64 正确舍入（而非位型截断）。

### 同根因 F 的其余 5 个测试

以下测试的失败行全部是「f80 变量与 f80 **字面常量**比较/运算」，与 ld_size 同一根因（`C23/CG/ISelFloat.lean` `f80Push`），复现与原因不再重复，只列差异行：

### lang/types_float/ld_arith

- **失败行**：15 行中第 1-5、7-15 行（如 `a + b == 3.0L` → 0，期望 1；`a * b == 1.25L` → 0）。`a = 2.5L, b = 0.5L` 本身就是被根因 F 损坏的常量初始化，右侧 `3.0L` 等常量同样损坏。
- **文件**：`C23/CG/ISelFloat.lean`（`f80Push`）。

### lang/types_float/ld_compare

- **失败行**：第 7、9、10、12 行（`1 < 1.5L`、`-1 == -1.0L`、`0.5L == 0.5f`、`0.3L > 0.3`），全部含 f80 字面常量。
- **文件**：`C23/CG/ISelFloat.lean`（`f80Push`）。

### lang/types_float/ld_prec

- **失败行**：第 1 行 `(long long)(third * 1.0e18L)` → `-9223372036854775808`（`third = 1.0L/3.0L` 两个常量都被根因 F 损坏，乘积为垃圾，`fptosi` 越界饱和为 INT64_MIN）；第 4、6、7、8、10 行的 f80 常量比较同样失败。
- **文件**：`C23/CG/ISelFloat.lean`（`f80Push`）。

### lang/types_float/d_literal

- **失败行**：第 7 行 `(int)(2.5L == 2.5)` → 0（其余 19 行全过）。`2.5L` 被 `f80Push` 损坏（实测打印为 `-0.00`）。
- **文件**：`C23/CG/ISelFloat.lean`（`f80Push`）。

### lang/types_float/d_arith_uac

- **失败行**：第 10 行 `(int)(1.5 + 2.0L == 3.5L)` → 0。`2.0L`、`3.5L` 常量被根因 F 损坏；`sizeof` 相关的 UAC 行全部正确。
- **文件**：`C23/CG/ISelFloat.lean`（`f80Push`）。

---

## 已通过的 15 个测试（SNAP-5 时失败，现已在 main 上通过）

以下 id 在 main@b2c9431 + `--libc host` 下全部 PASS，供验收脚本核对。SNAP-5 时的失败原因与现状：

| 测试 id | SNAP-5 根因 | 现状 |
|---|---|---|
| asm/fp01_sse_arith | A（XMM 溢出重载冲突） | `0883b97` W4-REGALLOC 修复后通过 |
| asm/fp02_sse_cmp | A | 通过 |
| lang/types_float/cvt_small | A | 通过 |
| lang/types_float/d2f_narrow | A | 通过 |
| lang/types_float/d_arith_prec | A | 通过 |
| lang/types_float/d_compare | A | 通过 |
| lang/types_float/d_div_exact | A | 通过 |
| lang/types_float/d_scale | A | 通过 |
| lang/types_float/f2d_widen | A | 通过 |
| lang/types_float/f2i_trunc | A + W4-LEXPR | 通过 |
| lang/types_float/f2ll_trunc | 同上 | 通过 |
| lang/types_float/f2u | W4-SOPS（cmov 条件）+ W4-REGALLOC（sitofp 参数序） | 通过 |
| lang/types_float/i2f_round | W4-REGALLOC（ISelFloat sitofp/uitofp 参数序修复） | 通过 |
| lang/types_float/f_arith_mix | A | 通过 |
| lang/types_float/f_arith_prec | A | 通过 |

（注：上表「根因」列沿用 SNAP-5 分诊的字母编号；个别测试的精确修复 commit 以 `git log -- tests/c/<id>` 为准，此处按修复轮次归纳。）

---

## 按文件汇总

| 负责文件 | 根因 | 失败测试数 | 测试 id |
|---|---|---|---|
| `C23/CG/ISelFloat.lean`（`f80Push` :103-111） | F：f80 常量按低 64 位 + `fldl` 物化 | 6 | ld_arith、ld_compare、ld_prec、ld_size、d_literal、d_arith_uac |
| `C23/Asm/Parse.lean`（`cvtOpOf` :478、`cvtWidth` :514）→ `C23/Asm/EncodeSSE.lean` :153-162 | G：`cvtsi2sd` 误判为 cvtsi2ss；cvt 宽度忽略 64 位 GPR 目标（丢 REX.W） | 1 | asm/fp03_sse_conv |

**修复建议优先级**：先修 F（一处改动救活 6 个测试），再修 G（2 个子问题，均在 `C23/Asm/Parse.lean` 的宽度/助记符判定）。

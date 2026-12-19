# W4-TRI-LEX：词法/字面量运行期错误分诊报告

SNAP-5 集成（c23cc 编译测试、链接 clang 编译的 libc，`--libc host` 混合模式）中 10 个
词法/字面量相关测试的运行期错误分诊。本任务不改编译器代码，只做根因分析。

复现方式：`python3 scripts/run_tests.py --libc host --filter '^<id>$' -v`；
定位手段：`./.lake/build/bin/c23cc --emit-ir`（IR 正确 → 后端问题）、`-S` 看汇编。

## 结论概览

10 个测试归结为 **3 个独立根因**：

| # | 根因 | 负责文件 | 受影响测试 |
|---|------|----------|------------|
| 1 | 寄存器分配器把同一条指令的所有溢出 XMM 操作数都装入唯一的溢出暂存寄存器 xmm15，≥2 个溢出浮点操作数时互相覆盖 | 后端 `CG/RegAlloc.lean`（`rewriteInstr`） | 6 个浮点测试 |
| 2 | 整数字面量 `u`+`ll` 组合后缀的类型选成 `long long`，丢掉 unsigned（§6.4.4.1p5） | Sema（`Sema/Expr.lean` `intConstType`） | `int_suffix_types` |
| 3 | 字符串字面量静态对象的数组类型把「字节数」当成「元素个数」（§6.4.5p6-7） | Sema（`Sema/Expr.lean` `checkStrLit`） | 3 个字符串测试 |

---

### lang/lex/float_dec_bits

- 阶段：后端代码生成（寄存器分配 / 溢出重写）。
- 现象：`show(1e16 + 2.0)` 输出 `4010000000000000`（= 4.0），期望 `4341c37937e08001`。同函数中不经过溢出重写的常量（`0.1`、`1e23`、`0.3`）全部正确。
- 复现（最小程序，≤15 行）：

```c
// FEATURES: lang.lex.float-dec
#include <stdio.h>
#include <string.h>
int main(void) {
  unsigned long long b;
  double d = 1e16 + 2.0;
  memcpy(&b, &d, 8);
  printf("%016llx\n", b);
  return 0;
}
```

- 原因：`CG/RegAlloc.lean` 的 `rewriteInstr`（253 行起）在重写溢出时，把该指令**所有**溢出的 XMM 虚拟寄存器都映射到唯一的溢出暂存寄存器 `xmmSpillScratch = 15`（27 行；`renX` 293–295 行，溢出装载 281–283 行）。`fadd` 的两个操作数都是溢出常量时，两条 `movsd slot,%xmm15` 中后一条覆盖前一条，`addsd %xmm15,%xmm15` 实际计算的是「最后装载的那个操作数 + 自己」。此处 1e16 与 2.0 均溢出，实际算出 2.0+2.0=4.0。相邻的 GPR 路径有 `spG.length > scratchRegs.length` 的保护（260–262 行）并配了 2 个暂存寄存器（r10/r11），XMM 路径既无数量保护也只有 1 个暂存寄存器。

### lang/lex/float_dec_extremes

- 阶段：后端代码生成（同根因 1）。
- 现象：`show(5e-324)` 位型正确（`0000000000000001`），但 `5e-324 > 0.0` 与 `5e-324 < 1e-300` 都输出 0，期望 `1 1`。
- 复现：

```c
// FEATURES: lang.lex.float-dec
#include <stdio.h>
int main(void) {
  printf("%d %d\n", 5e-324 > 0.0, 5e-324 < 1e-300);
  return 0;
}
```

- 原因：同 `lang/lex/float_dec_bits`（根因 1）。比较的两个浮点操作数都被溢出，`ucomisd %xmm15,%xmm15` 变成自比较：`x>x` 与 `x<x` 均为假，故两个比较都输出 0。注意字面量本身（经 `show` 传参、单操作数路径）是正确的，问题只出现在「一条指令 ≥2 个溢出浮点操作数」的场合。

### lang/lex/float_hex_basic

- 阶段：后端代码生成（同根因 1）。
- 现象：`(int)0x1p10` 正确输出 1024；`(int)(0x1p20 / 1024)` 输出 1，期望 1024。
- 复现：

```c
// FEATURES: lang.lex.float-hex
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)(0x1p20 / 1024));
  return 0;
}
```

- 原因：同根因 1。除法 `0x1p20 / 1024` 的两个操作数都溢出，`divsd %xmm15,%xmm15` 计算的是 v/v = 1.0，截断为 1。

### lang/lex/float_hex_bits

- 阶段：后端代码生成（同根因 1）。
- 现象：四个 `show(...)` 位型全部正确（含 `0x1p-1074` → `0000000000000001`），但 `0x1p-1074 > 0.0` 与 `0x1p-1074 < 1e-300` 输出 `0 0`，期望 `1 1`。
- 复现：

```c
// FEATURES: lang.lex.float-hex
#include <stdio.h>
int main(void) {
  printf("%d %d\n", 0x1p-1074 > 0.0, 0x1p-1074 < 1e-300);
  return 0;
}
```

- 原因：同 `lang/lex/float_dec_extremes`（根因 1）：比较的两个操作数都溢出到 xmm15，自比较恒假。十六进制浮点字面量本身的解析与位型是正确的。

### lang/lex/float_precision

- 阶段：后端代码生成（同根因 1）。
- 现象：第 2 行 `0x1p52 + 2.0 != 0x1p52` 为 0（期望 1）；第 3 行 `0.1+0.2 > 0.3` 为 0、`0.1+0.2 == 0.3` 为 1（期望 `1 0`，恰好颠倒）；第 4 行 `0x1p53 / 0x1p49` 截断后输出 1（期望 16）。
- 复现：

```c
// FEATURES: lang.lex.float-dec lang.type.float-arith
#include <stdio.h>
int main(void) {
  printf("%d %d\n", 0.1 + 0.2 > 0.3, 0.1 + 0.2 == 0.3);
  printf("%d\n", (int)(0x1p53 / 0x1p49));
  return 0;
}
```

- 原因：同根因 1。`==`/`>`/`/` 的两个操作数都溢出到 xmm15 后自比较/自除：`v==v`→1、`v>v`→0、`v/v`→1.0。三条失败行全部由此解释（`0x1p52+2.0 != 0x1p52` 自比较为假 → 0；`0.1+0.2==0.3` 自比较为真 → 1）。

### lang/lex/float_suffix_values

- 阶段：后端代码生成（同根因 1）。
- 复现：

```c
// FEATURES: lang.lex.float-suffix
#include <stdio.h>
int main(void) {
  printf("%d %d\n", 1.5f == 1.5, 0.1f == 0.1);
  printf("%d %d\n", (int)(0.1f * 10), (int)(0.5f * 4));
  return 0;
}
```

- 现象：`1.5f == 1.5` 正确输出 1；同行 `0.1f == 0.1` 输出 1（期望 0）；`(int)(0.1f * 10)` 输出 0（期望 1）、`(int)(0.5f * 4)` 输出 0（期望 2）。
- 原因：同根因 1。`0.1f == 0.1` 的两个操作数（float 常量与转换后的 double 常量）都溢出，`ucomisd` 自比较恒真 → 1；乘法 `mulsd %xmm15,%xmm15` 计算 v×v = 0.1f×0.1f ≈ 0.01 → 截断为 0（0.5f×4 同理得 0.25 → 0）。

### lang/lex/int_suffix_types

- 阶段：Sema（整数字面量类型选择，§6.4.4.1p5）。
- 复现：

```c
// FEATURES: lang.lex.int-suffix
#include <stdio.h>
#define T(x) _Generic((x), long long: 5, unsigned long long: 6, default: 0)
int main(void) { printf("%d\n", T(1ull)); return 0; }
```

- 现象：`T(1ull)`、`T(1LLU)`、`T(1llu)`、`T(1uLL)` 全部输出 5（`long long`），期望 6（`unsigned long long`）；`1u/1U/1l/1L/1ll/1ul` 等其余后缀全部正确。
- 原因：`Sema/Expr.lean` 的 `intConstType`（43 行起）中，`.llong` 分支（**55 行**）写成 `| .llong => pick [.llong]`，完全忽略 `uns` 标志；而相邻的 `.long` 分支（54 行）正确处理了 `if uns then pick [.ulong]`。词法器 `Lex/Literal.lean` 的 `parseIntSuffix` 对 `1ull/1LLU/1llu/1uLL` 都正确返回 `(unsigned=true, llong)`，问题在 Sema 侧把 `u` 丢弃。修复方向：`| .llong => if uns then pick [.ullong] else pick [.llong]`（C23 §6.4.4.1p5：带 u 后缀时类型序列只取 unsigned 分支）。

### lang/lex/string_prefix_sizes

- 阶段：Sema（字符串字面量静态对象构造，§6.4.5p6-7）。
- 现象：`sizeof(L"ab")` 输出 48（期望 12，Linux wchar_t=4 字节）、`sizeof(u"ab")` 输出 12（期望 6）、`sizeof(U"ab")` 输出 48（期望 12）、`sizeof(u"")` 输出 4（期望 2）、`sizeof(U"")` 输出 16（期望 8）；`sizeof(u8"ab")` 与 `sizeof("ab")` 正确。
- 复现：

```c
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)sizeof(L"ab"));
  printf("%d\n", (int)sizeof(u"ab"));
  printf("%d\n", (int)sizeof(U"ab"));
  return 0;
}
```

- 原因：`Sema/Expr.lean` 的 `checkStrLit`（75 行）构造数组类型时把**字节数**当成了**元素个数**：`(.array (CType.int k).q (.known bytes.size))`（**80 行**）。`bytes` 的长度 = `(units.length+1) × sz`，而元素个数应为 `units.length + 1`。于是 `sizeof` 被再乘一次元素宽度：u""（sz=2）×2、U""/L""（sz=4）×4。char/char8_t（sz=1）因乘数为 1 而侥幸正确。IR 证据：`sizeof(L"a")` 生成 `global .Lstr.1 size 32 align 4`（应为 size 8）。初始化字节本身正确，仅类型（元素个数）错误；顺带影响所有对该字面量做指针算术/`sizeof` 的场合。

### lang/lex/string_concat_prefix

- 阶段：Sema（同 `string_prefix_sizes`，根因 3）。
- 复现：

```c
#include <stdio.h>
int main(void) {
  printf("%d\n", (int)sizeof(L"a" "b"));
  return 0;
}
```

- 现象：`sizeof(L"a" "b")` 输出 48（期望 12）；`sizeof(u8"a" "b")`、元素访问 `u8"a" "b"[0/1]`、`L"a" "b"[1]`、`"x" u8"y"[1]` 均正确。
- 原因：同根因 3。拼接后 3 个 wide code unit（含结尾 0），字节 12，类型被写成「12 个 int 的数组」→ 48。同一 `checkStrLit` 路径，同一处 `.known bytes.size`。

### lang/lex/string_wide_nul

- 阶段：Sema（同 `string_prefix_sizes`，根因 3）。
- 复现：

```c
#include <stdio.h>
int main(void) {
  printf("%d %d %d\n", (int)sizeof(L"a"), (int)sizeof(u"a"), (int)sizeof(U"a"));
  return 0;
}
```

- 现象：`sizeof(L"a")` 输出 32（期望 8）、`sizeof(u"a")` 输出 8（期望 4）、`sizeof(U"a")` 输出 32（期望 8）；元素取值 `L"ab"[2]` 等全部正确（经数组衰减读取的是初始化字节，不受类型错误影响）。
- 原因：同根因 3（`Expr.lean:80`，`.known bytes.size` 应为 `units.length + 1`）。

---

## 按文件汇总

| 文件 | 根因 | 测试 |
|------|------|------|
| `CG/RegAlloc.lean`（`rewriteInstr`，XMM 溢出暂存冲突） | 1 | `lang/lex/float_dec_bits`、`lang/lex/float_dec_extremes`、`lang/lex/float_hex_bits`、`lang/lex/float_precision`、`lang/lex/float_suffix_values` |
| `Sema/Expr.lean`（`intConstType`，`.llong` 分支丢 unsigned） | 2 | `lang/lex/int_suffix_types` |
| `Sema/Expr.lean`（`Expr.lean:80`，字节数当元素数） | 3 | `lang/lex/string_prefix_sizes`、`lang/lex/string_concat_prefix`、`lang/lex/string_wide_nul` |

修复建议（供下一轮修复任务参考，本任务未改动任何代码）：
1. `RegAlloc.rewriteInstr`：为 XMM 溢出操作数按指令分配多个暂存寄存器（或对 `spX.length > 1` 直接报错，与 GPR 路径对齐），并让 `checkAllocation` 覆盖重写后的程序。
2. `Expr.lean:55`：`.llong` 分支按 `uns` 选择 `.ullong`。
3. `Expr.lean:80`：数组长度用 `units.length + 1` 而非 `bytes.size`。

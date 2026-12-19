# W4-TRI-R3D：语言——其余 C23 特性测试分诊报告（第 3 轮）

对 SNAP-8（c23cc 编译测试、链接 clang 编译的 libc，`--libc host` 混合模式）中
25 个「语言：其余 C23 特性测试（常量、转换、声明、指针、初始化）」失败的根因分诊。
本任务不改编译器代码，只做根因分析，作为下一轮修复任务的依据。

复现方式：`python3 scripts/run_tests.py --libc host --filter '^<id>$' -v`；
定位手段：`./.lake/build/bin/c23cc --emit-ir`（IR 正确 → 后端问题；IR 错误 → Sema/下降问题）、`-S` 看汇编。

## 结论概览

25 个测试归结为以下独立根因：

| # | 根因 | 负责文件 | 受影响测试 |
|---|------|----------|------------|
| 1 | 文件作用域 `constexpr` 对象被声明成普通全局对象，其值不进常量求值 | `Sema/Decl.cpp`（`fileObject`） | 2 个 c23decl/constexpr 测试 |
| 2 | 文件作用域 `constexpr` 同上（case 标签变体） | 同上 | 1 个 |
| 3 | VLA 指针类型兼容性缺失 | `Sema/Types.cpp`（`compatible`） | 1 个 |
| 4 | `_Bool` 显式转换走普通截断，没有 `!= 0` 判零 | `Sema/ExprOps.cpp`（`convertCast`） | 6 个 bool/cast 测试 |
| 5 | VLA 行尺寸：`sizeof m[0]` 用了整个数组的尺寸乘积 | `Sema/Expr.cpp`（`vlaSizeOfExpr`） | 1 个 |
| 6 | `sizeof` 对 VLA 重新下降尺寸表达式，副作用执行两次 | `Sema/Expr.cpp`（`vlaSizeof`） | 1 个 |
| 7 | 零长度数组被拒绝（ICE 求值本身正确；测试依赖 GCC 扩展） | `Decl.cpp:196` | 1 个 |
| 8 | 枚举器整表求值后才声明（作用域缺失） | `declareEnum` | 3 个 |
| 9 | 位域提升保留 unsigned 基类型 | `Sema/Expr.cpp`（位域提升） | 1 个 |
| 10 | `_BitInt(N)` 算术不按 2^N 回绕 | `IR/GenExpr.cpp`（_BitInt 下降） | 1 个 |
| 11 | 枚举位域按基类型符号扩展读出负值 | 位域载入（Sema/IR） | 1 个 |
| 12 | `enum F : int;` 前置声明与定义不合并（两个 tag id） | `Sema/Decl.cpp`（`addTag`） | 1 个 |
| 13 | VLA 基址跨基本块存活却分配在会被破坏的物理寄存器 %rax | `Backend/RegAlloc.cpp` + `Backend/ISel.cpp:166` | 1 个 |
| 14 | 形参数组维度引用不到前面的形参（未建形参作用域） | `Sema/Decl.cpp`（`applyDerived`） | 1 个 |
| 15 | `static` 复合字面量每次求值生成新栈临时 | `Sema/Expr.cpp`（`checkCompoundLit`） | 2 个 |
| 16 | 字符串字面量不去重，地址常量比较失败 | IR/CG 字面量发射 | 1 个 |

---

### lang/c23decl/constexpr-enum

- 领域：Sema（文件作用域声明 → 常量求值）。
- 文件：`Sema/Decl.cpp`（`fileObject`，约 418–448 行；对照 `blockObject` 的 `.constexpr` 分支 474–485 行）。
- 复现：

```c
#include <stdio.h>
enum E { E0, E1, E2 };
constexpr int FROM_ENUM = E2;
constexpr int MASK = (1 << 4) - 1;
int main(void) {
  constexpr int LOCAL = FROM_ENUM + MASK;   /* 此处报错 */
  printf("%d %d %d\n", FROM_ENUM, MASK, LOCAL);
  return 0;
}
```

- 结论：文件作用域 `constexpr` 声明走 `fileObject`，而它完全忽略 `.constexpr`
  存储类，把对象声明成普通 `.global`，没有像 `blockObject` 的 `.constexpr`
  分支那样 `declareOrd name (.constexprObj …)`。于是 `FROM_ENUM`/`MASK` 在后续
  常量表达式中只是普通全局变量，`checkConstInt`（`Sema/Expr.lean:712`）无法折叠，
  报「不是整数常量表达式」。C23 6.7.2p5：`constexpr` 对象可用于常量表达式。
  块作用域 `constexpr`（`blockObject`）是正确的。

### lang/c23decl/constexpr-scope

- 领域：Sema（同上：文件作用域 `constexpr` 不进常量求值）。
- 文件：同 constexpr-enum（`Sema/Decl.cpp` `fileObject`）。
- 复现：

```c
constexpr int SIZE = 4;
int table[SIZE] = {1, 2, 3, 4};
int f(int x) {
  switch (x) { case SIZE - 2: return 1; case SIZE: return 2; }
  return 0;
}
```

- 结论：同 constexpr-enum——文件作用域 `constexpr int SIZE` 被声明成普通全局
  对象，其值不进 ICE，`case` 标签（C23 6.6p7 要求整数常量表达式）折叠失败。
  `table[SIZE]` 能过是因为数组维度走了 VLA 路径而非 ICE 检查。

### lang/decl/t45_vla_ptr

- 领域：Sema（指针类型构造与兼容性判断）。
- 文件：`Sema/Decl.cpp`（`applyDerived` 数组分支）+ `Sema/Types.cpp`（`compatible`）。
- 复现：

```c
#include <stdio.h>
int main(void) {
  int n = 4;
  int v[n];
  int (*p)[n] = &v;
  printf("%zu\n", sizeof *p);   /* 期望 16 */
  return 0;
}
```

- 结论：`int (*p)[n] = &v` 报 incompatible pointer types——VLA 维度在类型里只以
  `.vla id`（唯一 id）记录，`compatible` 不比较 VLA 维度表达式，两个 `int[n]`
  派生出的指针类型被判为不同类型。C23 6.2.7：两个 VLA 类型维度相同（运行期值
  相等）即兼容。

### lang/expr_arith/cst_01_int

- 领域：显式转换到 `_Bool`。
- 文件：`Sema/ExprOps.cpp`（`convertCast`，218–244 行）。
- 复现：

```c
int x = 3;
int y = (int)(_Bool)x;   /* 期望 1，实际 3 */
```

- 结论：`convertCast` 把 `_Bool` 当普通整数目标——`e.ty.isInteger && t.ty.isInteger`
  → `trunc`（IR：`trunc i32 3 to i8`），没有 `!= 0` 判零比较，3 截断后仍为 3。
  隐式转换路径 `convertAssign`（`ExprOps.lean:189`）正确使用 `toBoolOf`。
  修复：`convertCast` 顶部加 `if t.ty == .int .bool then toBoolOf e`。

### lang/expr_ptr/szvla_2d

- 领域：Sema（`sizeof` 对 VLA 成员的尺寸计算）。
- 文件：`Sema/Expr.cpp`（`vlaSizeOfExpr`，494–505 行）。
- 复现：

```c
#include <stdio.h>
int main(void) {
  int r = 3, c = 4;
  int a[r][c];
  printf("%zu %zu\n", sizeof a, sizeof a[0]);
  return 0;
}
```

- 结论：期望 `48 16`，实际 `48 48`：`sizeof a` 正确（r·c·4 = 48），`sizeof a[0]`
  错误（应为行尺寸 c·4 = 16，实际也是 48）。`a` 的 VLA 尺寸记录为完整乘积
  `r·(c·4)`（`applyDerived` 的 `makeSizeMul`），`vlaSizeOfExpr` 对
  `.deref (.ptrAdd … (some sz))` 返回的 `sz` 是**整个数组**的乘积，而不是元素
  类型（行 `int[c]`）的尺寸。行尺寸应取记录乘积的「尾部」（`vlaBytes` 的
  `recorded` 尾项），即 c·4。IR 证实：`sizeof a[0]` 被下降为
  `%12 = mul i64 %8, %11`（r × c·4）。

### lang/expr_ptr/szvla_eval

- 领域：Sema（`sizeof` 对 VLA 的尺寸表达式重求值）。
- 文件：`Sema/Expr.cpp`（`vlaSizeof` 494–505 行）+ `Sema/Decl.cpp`
  （`applyDerived` 记录 `makeSizeMul` 的方式）。
- 复现：

```c
#include <stdio.h>
int main(void) {
  int k = 0;
  int w[k += 3];
  printf("%d %zu\n", k, sizeof w);
  return 0;
}
```

- 结论：IR 中 `k += 3` 被下降**两次**：一次给 alloca
  （`%1 = add i32 %0, 3; store`），一次给 `sizeof`（`%7 = add i32 %6, 3; store`），
  副作用执行两遍（k 变 6，尺寸按 6·4 = 24 计算）。VLA 声明时记录的 `vlaSize`
  是**可重新下降的 TExpr**（含 `k += 3` 的 AST），而不是求好的 SSA 值。
  修复方向：声明时把尺寸表达式求值一次存为 SSA 临时值，`sizeof` 只读该值。

### lang/init/compound_static

- 领域：Sema/IR（`static` 复合字面量的存储期）。
- 文件：`Sema/Expr.cpp`（`checkCompoundLit`，568–584 行）。
- 复现：

```c
#include <stdio.h>
int *f(void) { return (static int[]){0}; }
int main(void) {
  int *a = f(); *a = 42;
  int *b = f();
  printf("%d\n", *b);   /* 期望 42（static 存储期），实际 0 */
  return 0;
}
```

- 结论：`checkCompoundLit` 把 `storage` 参数丢弃（`let _ := storage`），一律按
  临时对象处理。C23 6.5.2.5p7：`static` 限定符的复合字面量具有静态存储期，
  每次求值同一对象。修复方向：`storage == .static` 时走 `addStaticObj`
  （复用文件作用域 `static` 对象的路径）。

### lang/w5_concepts/repr_bool

- 领域：Sema/IR（显式转换到 `_Bool`）。
- 文件：`Sema/ExprOps.cpp`（`convertCast`，218–244 行）。
- 复现：

```c
#include <stdbool.h>
#include <stdio.h>
int main(void) { printf("%d\n", (bool)2 == 1); return 0; }
```

- 结论：期望 `1 1 1 1 1`，实际 `1 1 0 1 1`——`(bool)2 == 1` 为假，即 `(bool)2`
  得 0。同 conv_17_bool——`convertCast` 把 `_Bool` 当普通整数目标做 `trunc`
  （IR：`trunc i32 2 to i8`），没有 `!= 0` 判零比较。
  修复：`convertCast` 顶部对 `_Bool` 目标走 `toBoolOf`。

### lang/w5_const/addr_string

- 领域：IR/CG（字符串字面量对象的唯一性）。
- 文件：IR/CG 字面量发射（`strLit` 的下降）。
- 复现：

```c
#include <stdio.h>
static const char *s1 = "hello";
static const char *s2 = &"hello"[1];
int main(void) { printf("%d\n", (int)(s2 - s1)); return 0; }
```

- 结论：两个 `"hello"` 字面量各自有独立对象，`&"hello"[1] - s1` = 7（整段距离）
  而非 1。字符串字面量不去重，每个出现位置发射一个独立 `.rodata` 对象。
  C23 6.5.2.5/6.4.5：相同字面量不要求去重，但该测试的期望输出（`s2 - s1 == 1`）
  依赖去重——同一内容的字面量必须共享存储（或至少 `"hello"` 与其 `[1]` 取址
  落在同一对象内）。修复方向：按内容哈希合并字面量对象（尾部长度可不同，
  需按「最长匹配」合并）。

### lang/w5_const/ice_bool_ops

- 领域：Sema（数组维度检查；ICE 求值本身正确）。
- 诊断：`int z[1 && 0]` 报 `error: array size must be positive`——ICE 求值正确（得 0），
  但 0 长度数组被拒绝。测试依赖 GCC 的零长数组扩展。
- 复现：

```c
int f(void) { int z[1 && 0]; return (int)sizeof z; }  /* GCC: 0 */
```

- 结论：`Sema/Decl.cpp:196` 一律拒绝大小为 0 的数组。C23 标准本身要求维度 > 0，
  这是「测试超出标准」而非编译器缺陷；若要对齐 GCC 需放开 0 长度数组扩展。
  建议上游把该测试的期望改为编译失败，或作为扩展实现。

### lang/w5_const/ice_case_labels

- 领域：Sema（枚举声明的作用域建立顺序）。
- 文件：`Sema/Decl.cpp`（`declareEnum`，330–390 行）。
- 复现：

```c
#include <stdio.h>
enum E { ONE = 1, TWO = ONE + ONE };
int main(void) { printf("%d\n", TWO); return 0; }
```

- 结论：`declareEnum` 先对**整个**枚举表逐项求值（`h.constInt x`），最后才统一
  `declareOrd n (.enumConst …)`。求值 `TWO = ONE + ONE` 时 `ONE` 还没进作用域。
  C23 6.7.2.2p2：枚举器在其声明符之后即进入作用域，后面的枚举器可以引用它。
  修复方向：边求值边 `declareOrd`（增量声明）。

### lang/w5_const/ice_enum

- 领域：Sema（同上：枚举器作用域）。
- 文件：同 ice_case_labels（`Sema/Decl.cpp` `declareEnum`）。
- 复现：

```c
enum T { A = 1, B = A + 1, C = B * 3 };
int t[C];
```

- 结论：同 ice_case_labels——`declareEnum` 整表求值完才声明，后面的枚举器
  引用不到前面的。修复方向同上（增量声明）。

### lang/w5_conv/conv_02_prom_bitfield

- 领域：Sema（位域的整型提升，6.3.1.1p2）。
- 诊断：`s.u31 + 0`（31 位无符号位域 + int）的 `_Generic` 选中 `unsigned int`，
  期望 `int`（int 能表示 31 位位域的全部值，应提升为 int）。
- 文件：`Sema/Expr.cpp`（位域表达式的类型/提升计算）。
- 修复方向：位域整型提升时，若位域宽度 < int 宽度（或宽度 == 32 但基类型无符号
  而值域可被 int 表示），提升结果应为 `int`；当前实现保留了 `unsigned int` 基类型。

### lang/w5_conv/conv_17_bool

- 领域：Sema/IR（显式转换到 `_Bool`）。
- 文件：`Sema/ExprOps.cpp`（`convertCast`，218–244 行）。
- 诊断：`(bool)` 转换结果错误（如 `(bool)2` 得 0）。
- 修复：`convertCast` 顶部加 `if t.ty == .int .bool then toBoolOf e`。

### lang/w5_conv/conv_21_float_to_bool

- 领域：Sema/IR（浮点 → `_Bool` 显式转换）。
- 文件：同 conv_17（`Sema/ExprOps.cpp` `convertCast`）。
- 诊断：`(bool)0.0`/`(bool)0.5` 等浮点源转换结果错误——浮点 → `_Bool` 走了
  数值截断而非 `!= 0.0` 判零。
- 修复：`convertCast` 对浮点源同样先 `toBoolOf`（浮点判零比较）。

### lang/w5_conv/conv_27_ptr_bool

- 领域：Sema/IR（指针 → `_Bool`）。
- 文件：同 conv_17（`Sema/ExprOps.cpp` `convertCast`）。
- 诊断：`(bool)ptr` 结果错误——指针 → `_Bool` 未做 `!= NULL` 判零。
- 修复：`convertCast` 对指针源同样先 `toBoolOf`。

### lang/w5_declr/a08_vla_basic

- 领域：Sema（冲突重声明检查）。
- 文件：`Sema/Decl.cpp`（`fileObject`/重声明检查）。
- 诊断：`int x = 1; double x = 2;` 被接受，无诊断（该测试是 compile-fail 测试）。
- 复现：

```c
int x = 1;
double x = 2;   /* 期望报错：conflicting redeclaration */
```

- 结论：文件作用域重声明只检查了链接性/同类型，未比较声明类型是否冲突。
  C23 6.7p3：同一作用域中同一标识符的声明不得冲突。
  修复方向：`fileObject` 在已有同名对象时比较 `declaredType`，不一致报错。

### lang/w5_declr/a12_vla_unspec_proto

- 领域：Sema/IR（显式转换到 `_Bool`）。
- 文件：同 conv_17（`Sema/ExprOps.cpp` `convertCast`）。
- 诊断：`(bool)` 算术转换结果错误（如 `(bool)3` 得 3）。
- 修复：同 conv_17——`convertCast` 对 `_Bool` 目标走 `toBoolOf`。

### lang/w5_expr1/cl-storage

- 领域：后端（寄存器分配）。
- 文件：`Backend/RegAlloc.cpp`（活跃区间/溢出）+ `Backend/ISel.cpp`（`.alloca`）。
- 诊断：`signal/exit -11`（段错误）。IR 正确（`%3 = alloca %2`，基址 vreg %3 跨块存活），
  汇编显示基址被物化到物理 %rax 后，循环体内的算术（`movq %rdx,%rax`、`movl %rcx,%rax`）
  把 %rax 破坏，段错误。
- 复现：

```c
#include <stdio.h>
int main(void) {
  int n = 4;
  int a[n];
  for (int i = 0; i < n; i++) a[i] = i * 2;
  int s = 0;
  for (int j = 0; j < n; j++) s += a[j];
  printf("%d\n", s);
  return 0;
}
```

- 原因：VLA 基址（`.alloca` 的结果 vreg）跨基本块存活，但线性扫描把它分配到
  调用方保存的 %rax 且**不溢出**；任何中间指令破坏 %rax 后基址即丢失。
  修复方向：跨块存活的值优先分配被调用方保存寄存器，或溢出到栈槽
  （`RegAlloc` 头注释声称已有该策略，但对 `.alloca` 结果未生效）。

### lang/w5_init/const_expr

- 领域：Sema（函数定义中形参作用域）。
- 文件：`Sema/Decl.cpp`（`applyDerived` `.func` 分支 / 形参声明顺序）。
- 诊断：`int sum(int n, int a[n])` 定义报
  `error: use of undeclared identifier 'n'`（6:22）——处理形参 `a` 的数组维度时，
  前面的形参 `n` 还没进作用域。
- 修复方向：函数定义中先把全部形参声明进作用域，再解析各形参的类型
  （C23 6.2.1p7：函数原型作用域覆盖所有形参）。

### lang/w5_spec/n07_obj_redecl

- 领域：Sema/IR（`static` 复合字面量的存储期）。
- 文件：同 compound_static（`Sema/Expr.cpp` `checkCompoundLit`）。
- 诊断：与 compound_static 同根因——`static` 复合字面量每次求值生成新栈临时，
  不具静态存储期与唯一对象。
- 修复方向：同 compound_static（`storage == .static` 走 `toBoolOf`）。

### lang/w5_spec/t11_bool_arith

- 领域：Sema（同上：枚举器作用域）。
- 文件：同 ice_case_labels（`Sema/Decl.cpp` `declareEnum`）。
- 诊断：`enum { E1 = 4, E2 = E1 * 4 }` 报 `use of undeclared identifier 'E1'`，
  数组维度/初始化常量随之失败。
- 复现：

```c
enum V { E1 = 4, E2 = E1 * 4 };
int buf[E2];
```

- 说明：与 ice_case_labels 同根因（`declareEnum` 整表求值完才声明），
  修复后应一并通过。

### lang/w5_spec/t14_bitint_wrap

- 领域：IR（`_BitInt(N)` 算术的模 2^N 回绕）。
- 诊断：`unsigned _BitInt(4)` 的 `15 + 1` 得 16（期望 0），`15 * 15` 得 225（期望 1）。
- 文件：`IR/GenExpr.cpp`（_BitInt 算术下降）。
- 原因：_BitInt 值映射到 i8（N ≤ 8）后做普通 i8 算术，没有 `and` 掩码回绕。
  C23 6.2.5p13：无符号 _BitInt 算术按 2^N 模运算。
- 修复方向：_BitInt 算术结果按 2^N 掩码（`and`），或提升到 i32 后 `urem`。

### lang/w5_tags/p16_bitfield_enum

- 领域：Sema/IR（枚举位域的读取符号性）。
- 诊断：`struct C { enum Color c : 2; }`（`enum Color { RED, GREEN, BLUE }`）中
  `x.c = BLUE`（2）读回 -2——2 位位域按有符号处理。
- 期望：枚举 Color 的值域 0..3 全部非负，2 位位域应按无符号读取（GCC 行为一致）。
- 修复方向：位域的符号性取「枚举底层类型的符号性」与「位域宽度能否表示全部
  枚举值」的合理组合；枚举位域宽度不足以表示负值时按无符号。

### lang/w5_tags/p34_enum_fwd_decl

- 领域：Sema（带固定底层类型的枚举的前置声明与定义合并）。
- 文件：`Sema/Decl.cpp`（`declareEnum`，`ens = some` 分支的 `addTag`）。
- 诊断：`enum F : int;` + `enum F : int { A = 7, B = 9 };` 报
  `error: incompatible pointer types in assignment`。
- 复现：

```c
enum F : int;
static enum F *gp;
enum F : int { A = 7, B = 9 };
int main(void) { enum F x = B; gp = &x; return (int)*gp; }
```

- 结论：`ens = none`（前置声明）路径在 tag 表里建了 id1；`ens = some`（定义）路径
  **总是** `addTag` 新建 id2，而不是补全 id1。两个 `enum F` 是不同类型，
  `enum F *` 与 `&x` 不兼容。修复方向：定义时若同名 tag 已存在且未完成，
  复用其 id（`complete := true`、写入 `enumUnderlying`）。

## 按文件汇总

| 负责文件 | 根因 | 测试 |
|---|---|---|
| `Sema/decl.cpp`（`fileObject`） | 文件作用域 `constexpr` 不进常量求值 | 2 个 c23decl/constexpr 测试 |
| `Sema/decl.cpp`（`declareEnum`） | 枚举器不增量声明；前置声明与定义不合并 | 枚举作用域组（3 个）、p34 枚举前置声明 |
| `Sema/decl.cpp:196` | 拒绝零长度数组 | ice_bool_ops |
| `Sema/expr.cpp`（`convertCast`） | 显式 cast 到 `_Bool` 无判零 | 6 个 bool/cast 测试 |
| `Sema/expr.cpp`（位域提升） | 位域提升保留 unsigned | conv_02 位域提升 |
| `Sema/expr.cpp`（_BitInt） | `_BitInt(N)` 算术不按位宽回绕 | t2104 位整回绕 |
| 后端 `regalloc.cpp` + `isel.cpp` | VLA 基址分配在会被破坏的 %rax | a08 VLA 段错误 |
| 后端 `vlaSizeOf` | VLA 行尺寸取整组乘积 | sz VLA 2d |
| 后端 `vlaSizeof` | `sizeof` 重下降 VLA 尺寸表达式 | sz VLA eval |
| 中端 `Sema/decl.cpp` + `types.cpp` | VLA 指针类型不兼容 | t45 VLA 指针 |
| 中端 `Sema/decl.cpp`（`applyDerived`） | 形参数组维度引用不到前面的形参 | a12 VLA 不定形参 |
| 中端 `Sema/stmt.cpp`（`checkCompoundLit`） | `static` 复合字面量每次新建临时 | compound_static、cl_storage |
| 中端 `Sema/decl.cpp`（重声明检查） | 冲突重声明无诊断 | n07 对象重声明 |
| 中端 IR/CG 字面量发射 | 字面量不去重 | addr 字符串 |

## 修复优先级建议

1. **一组修复覆盖 6 个测试**：显式 cast 到 `_Bool`（`convertCast` 加一个分支）。
2. **一组修复覆盖 3 个测试**：枚举器作用域（`declareEnum` 循环内 `declareOrd`）。
3. 中端其余各根因覆盖 1 个测试；其中 VLA 基址寄存器破坏（段错误）与
   文件作用域 `constexpr` 影响面最大，建议优先。

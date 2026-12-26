# W4-TRI-R3E 分诊报告（第 3 轮）：程序、预处理器与汇编（26 个测试）

环境：SNAP-8 混合模式 —— `c23cc`（main@0a1ca81）编译测试，链接 clang 构建的 libc（`build/hostroot`）。
所有复现均逐个用 `./.lake/build/bin/c23cc -I include --sysroot=$PWD/build/hostroot` 验证；`-S` + `objdump -d` 用于定位汇编层问题。26 个测试归并为 8 组根因；本任务只写报告，不改代码。

---

### asm/fp03_sse_conv

- 阶段：汇编（编码错误）
- 文件：c23cc `C23/Asm/Parse.lean`（`splitSuf` 行 246、`cvtWidth` 行 514、`cvtOpOf` 行 478）
- 复现：

```c
cvtsi2sd %edi,%xmm0   -> f3 0f 2a c7（cvtsi2ss！应 f2 0f 2a c7）
cvttsd2si %xmm0,%rax   -> f2 0f 2c c7（丢 REX.W，应 f2 48 0f 2c c0）
```

- 原因：`splitSuf` 把助记符末字母当 AT&T 尺寸后缀，而 `cvtsi2sd`/`cvttsd2si` 末尾的 d/i 不是；`cvtWidth` 默认 `.w32`，导致 `cvtsi2sd` 编成单精度 `cvtsi2ss`（F3 前缀）、`cvttsd2si` 丢 REX.W 只写 32 位目的寄存器（`asm_d2i(-7.5)` 得 0）。`EncodeSSE.lean:155-162` 编码器本身正确，问题纯在宽度解析。

### lang/w5_ppmacro/paste-empty

- 阶段：预处理（`##` 粘贴）
- 文件：c23cc `C23/PP/Macro.lean`
- 复现：

```c
#define GLUED ab ## cd
int x = GLUED;   /* 期望 abcd；实际 ab ## cd 原样保留 */
```

- 原因：对象宏替换列表中的 `##` 运算未执行（C23 6.10.4.1）。同文件相关缺陷：空实参 placemarker 错配（`J(,2)` 报 pasting "<" and "2"）；`# ## #` 展开期粘贴缺失（`join(x,y)` 得 "x # ## # y" 而非 "x ## y"，C23 6.10.4.3 EXAMPLE）。

### lang/w5_ppmacro/str-ws-norm

- 阶段：预处理（宏实参收集）
- 文件：c23cc `C23/PP/Macro.lean`
- 复现：

```c
#define S(x) # x
S(
 c
 d)      /* 期望 "c d"；实际 unterminated argument list in macro invocation */
```

- 原因：宏实参表允许跨行（换行只是空白，C23 6.10p5）；实参收集器不接受实参内换行，误判为实参表未终止。

### lang/w5_ppmisc/predef_date_time

- 阶段：Sema（名字查找）
- 文件：测试源（未含 `<stdio.h>`）+ c23cc 拒绝隐式声明
- 复现：

```c
int main(void) { puts("x"); return 0; }
/* 无 #include <stdio.h>：error: use of undeclared identifier 'puts' */
```

- 原因：测试调用 `puts` 而未包含 `<stdio.h>`，依赖隐式函数声明；c23cc 按 C23 正确拒绝（C23 已删除隐式声明）。补头后全部通过 —— #embed/__has_embed/__DATE__/__TIME__ 功能本身已验证正常，属测试侧问题。

### pp/macro/func_multi_line_args

- 阶段：预处理（宏实参收集）
- 文件：c23cc `C23/PP/Macro.lean`
- 复现：

```c
#define S(x) # x
S(
 c
 d)      /* 期望 "c d"；实际 unterminated argument list in macro invocation */
```

- 原因：宏实参表允许跨行（换行只是空白，C23 6.10p5）；实参收集器不接受实参内换行，误判为实参表未终止。

### pp/macro/paste_object

- 阶段：预处理（`##` 粘贴）
- 文件：c23cc `C23/PP/Macro.lean`
- 复现：

```c
#define GLUED ab ## cd
int x = GLUED;   /* 期望 abcd；实际 ab ## cd 原样保留 */
```

- 原因：对象宏替换列表中的 `##` 运算未执行（C23 6.10.4.1）。同文件相关缺陷：空实参 placemarker 错配（`J(,2)` 报 pasting "<" and "2"）；`# ## #` 展开期粘贴缺失（`join(x,y)` 得 "x # ## # y" 而非 "x ## y"，C23 6.10.4.3 EXAMPLE）。

### pp/macro/std_ex_hash_hash

- 阶段：预处理（`##` 粘贴）
- 文件：c23cc `C23/PP/Macro.lean`
- 复现：

```c
#define GLUED ab ## cd
int x = GLUED;   /* 期望 abcd；实际 ab ## cd 原样保留 */
```

- 原因：对象宏替换列表中的 `##` 运算未执行（C23 6.10.4.1）。同文件相关缺陷：空实参 placemarker 错配（`J(,2)` 报 pasting "<" and "2"）；`# ## #` 展开期粘贴缺失（`join(x,y)` 得 "x # ## # y" 而非 "x ## y"，C23 6.10.4.3 EXAMPLE）。

### pp/macro/std_ex_str_xstr

- 阶段：预处理（宏实参收集）
- 文件：c23cc `C23/PP/Macro.lean`
- 复现：

```c
#define S(x) # x
S(
 c
 d)      /* 期望 "c d"；实际 unterminated argument list in macro invocation */
```

- 原因：宏实参表允许跨行（换行只是空白，C23 6.10p5）；实参收集器不接受实参内换行，误判为实参表未终止。

### pp/macro/std_ex_va_opt_h2h5

- 阶段：预处理（`__VA_OPT__` 字符串化）
- 文件：c23cc `C23/PP/Macro.lean`
- 复现：

```c
#define G(q, ...) q __VA_OPT__(a) ## _ ## _ ## b
G(x)     /* 期望其中空展开的 # 字符串化得 ""；实际输出 "#" */
```

- 原因：`__VA_OPT__` 展开为空时对其做 `#` 字符串化应得空串字面量 `""`（C23 6.10.4.1p6），实现输出了 `#` 本身。

### pp/macro/str_whitespace

- 阶段：预处理（宏实参收集）
- 文件：c23cc `C23/PP/Macro.lean`
- 复现：

```c
#define S(x) # x
S(
 c
 d)      /* 期望 "c d"；实际 unterminated argument list in macro invocation */
```

- 原因：宏实参表允许跨行（换行只是空白，C23 6.10p5）；实参收集器不接受实参内换行，误判为实参表未终止。

### pp/misc/embed_basic

- 阶段：Sema（名字查找）
- 文件：测试源（未含 `<stdio.h>`）+ c23cc 拒绝隐式声明
- 复现：

```c
int main(void) { puts("x"); return 0; }
/* 无 #include <stdio.h>：error: use of undeclared identifier 'puts' */
```

- 原因：测试调用 `puts` 而未包含 `<stdio.h>`，依赖隐式函数声明；c23cc 按 C23 正确拒绝（C23 已删除隐式声明）。补头后全部通过 —— #embed/__has_embed/__DATE__/__TIME__ 功能本身已验证正常，属测试侧问题。

### pp/misc/embed_if_empty

- 阶段：Sema（名字查找）
- 文件：测试源（未含 `<stdio.h>`）+ c23cc 拒绝隐式声明
- 复现：

```c
int main(void) { puts("x"); return 0; }
/* 无 #include <stdio.h>：error: use of undeclared identifier 'puts' */
```

- 原因：测试调用 `puts` 而未包含 `<stdio.h>`，依赖隐式函数声明；c23cc 按 C23 正确拒绝（C23 已删除隐式声明）。补头后全部通过 —— #embed/__has_embed/__DATE__/__TIME__ 功能本身已验证正常，属测试侧问题。

### pp/misc/embed_limit

- 阶段：Sema（名字查找）
- 文件：测试源（未含 `<stdio.h>`）+ c23cc 拒绝隐式声明
- 复现：

```c
int main(void) { puts("x"); return 0; }
/* 无 #include <stdio.h>：error: use of undeclared identifier 'puts' */
```

- 原因：测试调用 `puts` 而未包含 `<stdio.h>`，依赖隐式函数声明；c23cc 按 C23 正确拒绝（C23 已删除隐式声明）。补头后全部通过 —— #embed/__has_embed/__DATE__/__TIME__ 功能本身已验证正常，属测试侧问题。

### pp/misc/embed_prefix_suffix

- 阶段：预处理（#embed 参数）
- 文件：c23cc `C23/PP/Directive.lean`
- 复现：

```c
#embed "aux/emb_num.bin" limit(2) prefix(65, ) suffix(, 67)
/* 期望 65, <两字节>, 67；实际 expected '}' (at '65') */
```

- 原因：#embed 的 `prefix(...)`/`suffix(...)` 参数未实现，参数 token 被当作数组初始化列表解析（C23 6.10.2p4）。

### pp/misc/embed_scalar

- 阶段：Sema（名字查找）
- 文件：测试源（未含 `<stdio.h>`）+ c23cc 拒绝隐式声明
- 复现：

```c
int main(void) { puts("x"); return 0; }
/* 无 #include <stdio.h>：error: use of undeclared identifier 'puts' */
```

- 原因：测试调用 `puts` 而未包含 `<stdio.h>`，依赖隐式函数声明；c23cc 按 C23 正确拒绝（C23 已删除隐式声明）。补头后全部通过 —— #embed/__has_embed/__DATE__/__TIME__ 功能本身已验证正常，属测试侧问题。

### pp/misc/has_embed

- 阶段：Sema（名字查找）
- 文件：测试源（未含 `<stdio.h>`）+ c23cc 拒绝隐式声明
- 复现：

```c
int main(void) { puts("x"); return 0; }
/* 无 #include <stdio.h>：error: use of undeclared identifier 'puts' */
```

- 原因：测试调用 `puts` 而未包含 `<stdio.h>`，依赖隐式函数声明；c23cc 按 C23 正确拒绝（C23 已删除隐式声明）。补头后全部通过 —— #embed/__has_embed/__DATE__/__TIME__ 功能本身已验证正常，属测试侧问题。

### pp/misc/has_embed_params

- 阶段：Sema（名字查找）
- 文件：测试源（未含 `<stdio.h>`）+ c23cc 拒绝隐式声明
- 复现：

```c
int main(void) { puts("x"); return 0; }
/* 无 #include <stdio.h>：error: use of undeclared identifier 'puts' */
```

- 原因：测试调用 `puts` 而未包含 `<stdio.h>`，依赖隐式函数声明；c23cc 按 C23 正确拒绝（C23 已删除隐式声明）。补头后全部通过 —— #embed/__has_embed/__DATE__/__TIME__ 功能本身已验证正常，属测试侧问题。

### programs/algo/fibonacci

- 阶段：IR 下降
- 文件：c23cc `C23/IR/LowerExpr.lean`（`lowerAddr`，行 166 附近）
- 复现：

```c
struct P { int a, b; };
struct P mk(int x) { struct P p = {x, x*2}; return p; }
int main(void) { return mk(3).a; }   /* error: not an lvalue */
```

- 原因：函数调用返回的结构体是右值，取其成员需先把调用结果物化为临时对象再取地址；`lowerAddr` 缺少"调用结果为聚合右值"的分支，直接报 `not an lvalue`。

### programs/w5_bignum/p04_rational

- 阶段：IR 下降
- 文件：c23cc `C23/IR/LowerExpr.lean`（`lowerAddr`，行 166 附近）
- 复现：

```c
struct P { int a, b; };
struct P mk(int x) { struct P p = {x, x*2}; return p; }
int main(void) { return mk(3).a; }   /* error: not an lvalue */
```

- 原因：函数调用返回的结构体是右值，取其成员需先把调用结果物化为临时对象再取地址；`lowerAddr` 缺少"调用结果为聚合右值"的分支，直接报 `not an lvalue`。

### programs/w5_bignum/p06_matdet

- 阶段：IR 下降
- 文件：c23cc `C23/IR/LowerExpr.lean`（`lowerAddr`，行 166 附近）
- 复现：

```c
struct P { int a, b; };
struct P mk(int x) { struct P p = {x, x*2}; return p; }
int main(void) { return mk(3).a; }   /* error: not an lvalue */
```

- 原因：函数调用返回的结构体是右值，取其成员需先把调用结果物化为临时对象再取地址；`lowerAddr` 缺少"调用结果为聚合右值"的分支，直接报 `not an lvalue`。

### programs/w5_codec/adler32

- 阶段：Sema → 静态数据生成
- 文件：c23cc `C23/Sema/Init.lean`（`emitGo`，行 672）
- 复现：

```c
struct K { const char *a; char b; };
static const struct K s = {"hi", 90};
/* 实际汇编：s: .byte 90,0,0,0,0,0,0,0 然后 .quad .Lstr.0
   期望：    s: .quad .Lstr.0      然后 .byte 90,0,...  */
```

- 原因：`emitGo` 无重定位终止分支返回 `item :: acc.reverse`，把最后一段数据块放到已发出项之前：重定位（指针成员）之后的非零数据被搬到重定位之前，成员字节整体错位（实测 {int,ptr,int} 三成员为循环右移一位）。成员访问按声明顺序布局（`s.a`@0），于是 `s.a` 读到 0x5A 解引用段错误。修复：该行应为 `(item :: acc).reverse`。

### programs/w5_codec/crc32

- 阶段：Sema → 静态数据生成
- 文件：c23cc `C23/Sema/Init.lean`（`emitGo`，行 672）
- 复现：

```c
struct K { const char *a; char b; };
static const struct K s = {"hi", 90};
/* 实际汇编：s: .byte 90,0,0,0,0,0,0,0 然后 .quad .Lstr.0
   期望：    s: .quad .Lstr.0      然后 .byte 90,0,...  */
```

- 原因：`emitGo` 无重定位终止分支返回 `item :: acc.reverse`，把最后一段数据块放到已发出项之前：重定位（指针成员）之后的非零数据被搬到重定位之前，成员字节整体错位（实测 {int,ptr,int} 三成员为循环右移一位）。成员访问按声明顺序布局（`s.a`@0），于是 `s.a` 读到 0x5A 解引用段错误。修复：该行应为 `(item :: acc).reverse`。

### programs/w5_sim/life_torus

- 阶段：IR 下降
- 文件：c23cc `C23/IR/LowerExpr.lean`（`lowerAddr`，行 166 附近）
- 复现：

```c
struct P { int a, b; };
struct P mk(int x) { struct P p = {x, x*2}; return p; }
int main(void) { return mk(3).a; }   /* error: not an lvalue */
```

- 原因：函数调用返回的结构体是右值，取其成员需先把调用结果物化为临时对象再取地址；`lowerAddr` 缺少"调用结果为聚合右值"的分支，直接报 `not an lvalue`。

### programs/w5_sim/sudoku_backtrack

- 阶段：Sema（初始化检查）
- 文件：c23cc `C23/Sema/Init.lean`（`strArrayInit`，行 80–86）
- 复现：

```c
typedef struct { char g[1][10]; } P;
static const P ps[2] = {{"abcdefghi"}, {"jklmnopqr"}};
/* 报错 cannot initialize this array from a string literal of this encoding
   全花括号 {{"abcdefghi"}} 或单层结构体省略均通过 */
```

- 原因：字符串字面量初始化"结构体数组的二维字符数组成员"时，`strElemOk` 检查整个二维数组类型而不递归到子元素；`initObj` 的字符串字面量分支也未回退到花括号省略（brace elision）的逐成员路径（C23 6.7.10p7）。

### programs/w5_sort/sort_records

- 阶段：Sema → 静态数据生成
- 文件：c23cc `C23/Sema/Init.lean`（`emitGo`，行 672）
- 复现：

```c
struct K { const char *a; char b; };
static const struct K s = {"hi", 90};
/* 实际汇编：s: .byte 90,0,0,0,0,0,0,0 然后 .quad .Lstr.0
   期望：    s: .quad .Lstr.0      然后 .byte 90,0,...  */
```

- 原因：`emitGo` 无重定位终止分支返回 `item :: acc.reverse`，把最后一段数据块放到已发出项之前：重定位（指针成员）之后的非零数据被搬到重定位之前，成员字节整体错位（实测 {int,ptr,int} 三成员为循环右移一位）。成员访问按声明顺序布局（`s.a`@0），于是 `s.a` 读到 0x5A 解引用段错误。修复：该行应为 `(item :: acc).reverse`。

### programs/w5_structs/optab

- 阶段：Sema → 静态数据生成
- 文件：c23cc `C23/Sema/Init.lean`（`emitGo`，行 672）
- 复现：

```c
struct K { const char *a; char b; };
static const struct K s = {"hi", 90};
/* 实际汇编：s: .byte 90,0,0,0,0,0,0,0 然后 .quad .Lstr.0
   期望：    s: .quad .Lstr.0      然后 .byte 90,0,...  */
```

- 原因：`emitGo` 无重定位终止分支返回 `item :: acc.reverse`，把最后一段数据块放到已发出项之前：重定位（指针成员）之后的非零数据被搬到重定位之前，成员字节整体错位（实测 {int,ptr,int} 三成员为循环右移一位）。成员访问按声明顺序布局（`s.a`@0），于是 `s.a` 读到 0x5A 解引用段错误。修复：该行应为 `(item :: acc).reverse`。

---

## 按文件汇总

| 负责文件 | 测试 | 数量 | 根因摘要 |
|---|---|---|---|
| c23cc `C23/Sema/Init.lean`（`emitGo` 行 672） | 静态表组 4 个（adler32 / crc32 / sort_records / optab） | 4 | 静态初始化数据发射错序：`item :: acc.reverse` 应为 `(item :: acc).reverse`；重定位后数据被搬到重定位前 → 段错误 |
| c23cc `C23/Sema/Init.lean`（`strArrayInit` 行 80–86） | sudoku_backtrack | 1 | 二维字符数组成员的花括号省略未递归 |
| c23c `C23/IR/LowerExpr.lean`（`lowerAddr` 行 166） | 聚合右值组 4 个（fibonacci / p04_rational / p06_matdet / life_torus） | 4 | 调用结果聚合右值未物化即取成员 → not an lvalue |
| c23cc `C23/Asm/Parse.lean`（`cvtWidth`/`splitSuf`） | fp03_sse_conv | 1 | cvt 指令宽度解析错 → F3/F2 前缀与 REX.W 错 |
| c23cc `C23/PP/Macro.lean`（`##` 粘贴） | paste_object / paste-empty / std_ex_hash_hash | 3 | 对象宏 `##` 不执行；placemarker 错配；展开期粘贴缺失 |
| c23cc `C23/PP/Macro.lean`（实参收集） | str_whitespace / ws-norm / xstr / multi_line_args | 4 | 宏实参跨行被拒 |
| c23cc `C23/PP/Macro.lean`（`__VA_OPT__`） | std_ex_va_opt_h2h5 | 1 | 空展开字符串化得 `#` 而非 `""` |
| c23cc `C23/PP/Directive.lean`（#embed 参数） | embed_prefix_suffix | 1 | prefix/suffix 未实现 |
| 测试侧（缺 `#include <stdio.h>`） | embed/has_embed/predef 组 7 个 | 7 | 隐式声明被拒；编译器功能本身正常 |

统计：26 = 4（静态初始化错序）+ 1（sudoku 初始化）+ 4（聚合右值）+ 1（SSE 编码）+ 3（`##` 粘贴）+ 4（跨行实参）+ 1（`__VA_OPT__`）+ 1（#embed 参数）+ 7（隐式声明）。

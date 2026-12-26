# W4-TRI-NEG：负向测试分诊报告（应当编译失败却编译成功）

对象：SNAP-6（main@753c7ac）混合模式（c23cc 编译测试程序、链接 clang 编译的 host libc）下，
`python3 scripts/run_tests.py --libc host --filter '^neg/'` 中 42 个本任务负责的失败测试。
全部 42 个测试的实际行为一致：**c23cc 无任何诊断、编译成功**（harness 报
"compiled successfully but a diagnostic was required"），因此本报告每个条目的"实际输出"不再重复。

复现命令统一为：`python3 scripts/run_tests.py --libc host --filter '^<id>$' -v`；
定位手段：`./.lake/build/bin/c23cc --emit-ir t.c -o -`（看 IR）、`-S`（看汇编）、`-E`（看预处理输出）。

## 根因分组总览

| 组 | 根因 | 测试数 | 负责文件 |
|---|---|---|---|
| A | 重声明/重复定义兼容性检查整体缺失（§6.7p3、§6.9.1p3/p5） | 11 | `C23/Sema/Env.lean`（declareOrd 覆盖式写入）+ `C23/Sema/Decl.lean`（fileObject）+ `C23/Sema/Stmt.lean`（checkFunctionDef） |
| B | 对象类型完整性检查缺失（§6.7p7、§6.9.2p2、§6.5.3.2） | 5 | `C23/Sema/Decl.lean`（fileObject/blockObject）+ `C23/Sema/Stmt.lean`（参数）+ `C23/Sema/Expr.lean`（deref） |
| C | 数组/函数类型约束缺失（§6.7.7.2） | 5 | `C23/Sema/Decl.lean`（applyDerivedFull） |
| D | const 限定对象修改检查缺失（§6.5.16.2p3） | 7 | `C23/Sema/Expr.lean`（checkAssign/checkCompoundAssign/checkUnary） |
| E | 成员访问与逻辑与的类型约束缺失 | 2 | `C23/Sema/Expr.lean`（checkMember）+ `C23/Sema/ExprOps.lean`（pointeeOf）+ `C23/Sema/ExprOps.lean`（checkBinary） |
| F | 预处理宽容路径（## 位置、# 非形参、defined/__has_include 无实参、重复形参） | 6 | `C23/PP/Macro.lean`、`C23/PP/Directive.lean` |
| G | 词法转义范围检查缺失（§6.4.3p2、§6.4.4.4） | 4 | `C23/Lex/Literal.lean` |
| H | constexpr 限定符检查缺失（§6.7.2） | 2 | `C23/Sema/Stmt.lean`（checkFunctionDef）+ `C23/Sema/Decl.lean`（fileObject） |

---

## 组 A：重声明兼容性检查缺失

`C23/Sema/Env.lean:103` 的 `declareOrd` 直接 `sc.insert name e`（HashMap 覆盖式写入），
从不比较同一作用域内同名实体的类型兼容性；文件作用域的 `fileSyms` 表
（`C23/Sema/Decl.lean` 的 `fileObject`、`C23/Sema/Stmt.lean:198` 的 `checkFunctionDef`）
也只写入不比较。以下 11 个测试全部由此产生。

### neg/decl/conflict-object-function
阶段：Sema（声明检查）
文件：`C23/Sema/Env.lean`（declareOrd）、`C23/Sema/Decl.lean`（analyzeDeclaration 函数声明分支）
复现：
```c
int f;
int f(void);
```
期望：诊断 "redeclared as different kind of entity"（§6.7p3：同一标识符不能既声明为对象又声明为函数）。
实际：编译成功。`declareOrd` 把第二次声明直接覆盖写入，无 kind 比较。

### neg/decl/conflict-return-type
阶段：Sema（声明检查）
文件：`C23/Sema/Stmt.lean`（checkFunctionDef 第 197 行）
复现：
```c
int f(void);
void f(void) { }
```
期望：返回类型冲突的诊断（§6.7p3：重声明类型必须兼容）。
实际：编译成功。`checkFunctionDef` 直接 `declareOrd` + `fileSyms.insert`，不与已有声明比较返回类型。

### neg/decl/conflict-types-function
阶段：Sema（声明检查）
文件：`C23/Sema/Stmt.lean`（checkFunctionDef）、`C23/Sema/Decl.lean`（analyzeDeclaration 函数声明分支）
复现：
```c
int f(double);
int f(int);
```
期望：参数类型不兼容的诊断（§6.7p3）。
实际：编译成功。函数声明/定义路径均无类型兼容性比较。

### neg/decl/conflict-types-object
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（fileObject 第 399-426 行）
复现：
```c
int x;
double x;
```
期望：类型冲突的诊断（§6.7p3：同一对象的声明必须指定兼容类型）。
实际：编译成功。`fileObject` 的 tentative-definition 合并逻辑（第 420-424 行）只挑选"更完整"的类型，从不比较两个类型是否兼容。

### neg/decl/redef-function
阶段：Sema（函数定义）
文件：`C23/Sema/Stmt.lean`（checkFunctionDef 第 197-198 行）
复现：
```c
int f(void) { return 1; }
int f(void) { return 2; }
```
期望：诊断 "redefinition of 'f'"（§6.9.1p3：函数只能定义一次）。
实际：编译成功。`checkFunctionDef` 不检查 `fileSyms` 中该名字是否已带 `defined = true`。

### neg/decl/redef-object
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（fileObject 第 404-409 行）
复现：
```c
int x = 1;
int x = 2;
```
期望：诊断 "redefinition of 'x'"（§6.7p3：带初始化器的定义只能有一个）。
实际：编译成功。`fileObject` 带初始化器分支不检查 `fileSyms` 中 `defined` 标志，直接再次 `addStaticObj` + `declareOrd`。

### neg/decl/redef-typedef-conflict
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（analyzeDeclaration typedef 分支，第 486-493 行）
复现：
```c
typedef int T;
typedef double T;
```
期望：诊断 "typedef redefinition with a different type"（§6.7p3）。
实际：编译成功。typedef 分支直接 `declareOrd name (.typedef ty)`，不查 `lookupOrdCurrent` 比较旧类型。

### neg/decl/dup-object-block
阶段：Sema（块作用域声明）
文件：`C23/Sema/Decl.lean`（blockObject 自动对象分支，第 461-471 行）
复现：
```c
void f(void) { int x, x; }
```
期望：诊断 "redefinition of 'x'"（§6.2.1：同一作用域一个标识符只能命名一个对象）。
实际：编译成功。`blockObject` 自动对象分支直接 `declareOrd`，不先 `lookupOrdCurrent` 检查内层作用域是否已有同名实体。

### neg/decl/dup-enumerator
阶段：Sema（枚举声明）
文件：`C23/Sema/Decl.lean`（declareEnum 第 359-360 行）
复现：
```c
enum E { A, A };
```
期望：诊断 "duplicate enumerator 'A'"（§6.7.3.2：枚举符在其枚举内只能声明一次）。
实际：编译成功。`declareEnum` 循环里对每个枚举符直接 `declareOrd`，无重名检查。

### neg/decl/dup-parameter
阶段：Sema（函数定义）
文件：`C23/Sema/Stmt.lean`（checkFunctionDef 第 204-208 行）
复现：
```c
void f(int a, int a) { }
```
期望：诊断 "duplicate parameter name 'a'"（§6.9.1p5：同一标识符不得命名两个形参）。
实际：编译成功。形参循环直接 `declareOrd pname`，无重名检查。

### neg/decl/dup-parameter-body
阶段：Sema（函数定义）
文件：`C23/Sema/Stmt.lean`（checkFunctionDef 第 204-208 行）+ `C23/Sema/Decl.lean`（blockObject）
复现：
```c
void f(int a) { int a; }
```
期望：诊断 "redefinition of 'a'"（§6.9.1p5：形参名不得在函数体第一层重新声明）。
实际：编译成功。函数体走 `pushScope` 后形参与体内部声明分属两个 `ordScopes` 层，`declareOrd` 覆盖写入，无检查。

---

## 组 B：对象类型完整性检查缺失

对象声明路径（`C23/Sema/Decl.lean` 的 `fileObject`/`blockObject`、`C23/Sema/Stmt.lean` 的
形参处理）从不检查 `ty.ty.sizeOf?` 是否为 `none`；`C23/Sema/Expr.lean` 的 `checkUnary`
`.deref` 分支只拒绝 `void *`，不拒绝指向不完整记录类型的指针。

### neg/decl/incomplete-void-object
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（fileObject）
复现：
```c
void v;
```
期望：诊断 "incomplete type"（§6.7p7：void 是不完整类型，不能作为对象类型）。
实际：编译成功。`fileObject`/`blockObject` 均不检查类型完整性，`void` 对象被接受。

### neg/decl/incomplete-object-file
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（fileObject）
复现：
```c
struct S;
struct S s;
```
期望：诊断 "incomplete type"（§6.9.2p2：文件作用域对象不能有不完整类型）。
实际：编译成功。`fileObject` 的 tentative-definition 路径用 `sizeOf?` 判断"是否更完整"来挑类型，但从不因不完整而报错。

### neg/decl/incomplete-object-local
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（blockObject 自动对象分支）
复现：
```c
int main(void) { struct S s; return 0; }
```
期望：诊断 "incomplete type"（§6.7p7：无链接对象必须有完整类型）。
实际：编译成功。`blockObject` 直接 `newLocal`，不检查 `sizeOf?`。

### neg/decl/incomplete-parameter
阶段：Sema（函数定义）
文件：`C23/Sema/Stmt.lean`（checkFunctionDef 第 204-206 行）
复现：
```c
void f(struct S s) { }
```
期望：诊断 "incomplete parameter type"（§6.9.1p5：函数定义的形参必须有完整类型）。
实际：编译成功。形参循环只 `newLocal`，不检查 `pty.ty.sizeOf?`。

### neg/decl/incomplete-deref
阶段：Sema（表达式检查）
文件：`C23/Sema/Expr.lean`（checkUnary `.deref` 分支，第 155-161 行）
复现：
```c
struct S;
void f(struct S *p) { *p; }
```
期望：诊断 "dereferencing pointer to incomplete type"（§6.5.3.2）。
实际：编译成功。`.deref` 分支只拒绝 `elem.ty == .void`，指向不完整 struct 的指针被接受。

---

## 组 C：数组/函数类型约束缺失（§6.7.7.2）

`C23/Sema/Decl.lean` 的 `applyDerivedFull`（第 165-189 行）对数组与函数派生缺少全部约束检查。

### neg/decl/array-of-void
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（applyDerivedFull `.array` 分支）
复现：
```c
void a[3];
```
期望：诊断 "array element has incomplete type"（§6.7.7.2p1：数组元素必须有完整类型）。
实际：编译成功。`.array` 分支不检查元素类型，`void` 元素数组被接受。

### neg/decl/array-size-float
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（applyDerivedFull 第 177-186 行）
复现：
```c
int main(void) { int a[1.5]; return 0; }
```
期望：诊断 "array size is not an integer constant expression"（§6.7.7.2p1）。
实际：编译成功。`tryConstInt` 对 `1.5` 失败后静默走 VLA 路径（第 182-186 行），浮点下标被当作运行期长度。

### neg/decl/static-vla
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（applyDerivedFull + blockObject static 分支）
复现：
```c
void f(int n) { static int a[n]; }
```
期望：诊断 "static object cannot have variably modified type"（§6.7.7.2p4：静态存储期对象不得为变长修改类型）。
实际：编译成功。`blockObject` 的 static 分支不检查 VLA 标志，`static int a[n]` 被接受。

### neg/decl/function-returns-array
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（applyDerivedFull `.func` 分支）
复现：
```c
int f(void)[3];
```
期望：诊断 "function cannot return array type"（§6.7.7.2p1）。
实际：编译成功。`.func` 分支不检查返回类型。

### neg/decl/function-returns-function
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（applyDerivedFull `.func` 分支）
复现：
```c
int f(void)(void);
```
期望：诊断 "function cannot return function type"（§6.7.7.2p1）。
实际：编译成功。`.func` 分支不检查返回类型是否为函数类型。

---

## 组 D：const 限定对象修改检查缺失（§6.5.16.2p3）

`C23/Sema/Expr.lean` 的 `checkAssign`（第 189-197 行）、`checkCompoundAssign`（第 208-241 行）
与 `checkUnary` 的 `++`/`--` 分支（第 172-186 行）都只检查左值与算术类型，
从不检查 `lhs.ty.quals.const`。

### neg/decl/assign-const-object
阶段：Sema（表达式检查）
文件：`C23/Sema/Expr.lean`（checkAssign）
复现：
```c
int main(void) { const int c = 1; c = 2; return 0; }
```
期望：诊断 "assignment of read-only variable 'c'"（§6.5.16.2p3：左操作数必须是可修改左值）。
实际：编译成功。`checkAssign` 不检查 `quals.const`。

### neg/expr/assign_const_var
阶段：Sema（表达式检查）
文件：`C23/Sema/Expr.lean`（checkAssign）
复现：
```c
int main(void) { const int c = 1; c = 2; return 0; }
```
期望：诊断 "assignment of read-only variable"（§6.5.16.2p3）。
实际：编译成功。同 `neg/decl/assign-const-object`（同一根因，两个测试入口不同目录）。

### neg/expr/assign_const_array
阶段：Sema（表达式检查）
文件：`C23/Sema/Expr.lean`（checkAssign）
复现：
```c
int main(void) { const int a[3] = {1,2,3}; a[1] = 9; return 0; }
```
期望：诊断 "assignment of read-only location"（§6.5.16.2p3）。
实际：编译成功。`a[1]` 的限定符在 `checkIndex`/`checkPtrIndex` 中丢失或未传播到赋值检查。

### neg/expr/assign_const_deref
阶段：Sema（表达式检查）
文件：`C23/Sema/Expr.lean`（checkAssign）
复现：
```c
int main(void) { int x = 0; const int *p = &x; *p = 1; return 0; }
```
期望：诊断 "assignment of read-only location"（§6.5.16.2p3）。
实际：编译成功。`checkUnary .deref` 保留了 `elem` 的 quals，但 `checkAssign` 不看 quals。

### neg/expr/assign_const_member
阶段：Sema（表达式检查）
文件：`C23/Sema/Expr.lean`（checkAssign）
复现：
```c
struct S { const int f; };
int main(void) { struct S s = {1}; s.f = 2; return 0; }
```
期望：诊断 "assignment of read-only member 'f'"（§6.5.16.2p3）。
实际：编译成功。`checkMember` 第 430-431 行正确地把 const 传播到成员类型，但 `checkAssign` 不看 quals。

### neg/expr/assign_const_ptr
阶段：Sema（表达式检查）
文件：`C23/Sema/Expr.lean`（checkAssign）
复现：
```c
int main(void) { int x = 0; int *const p = &x; p = 0; return 0; }
```
期望：诊断 "assignment of read-only variable 'p'"（§6.5.16.2p3）。
实际：编译成功。指针对象自身的 const 在 `lhs.ty.quals.const`，`checkAssign` 不检查。

### neg/expr/incdec_const
阶段：Sema（表达式检查）
文件：`C23/Expr.lean`（checkUnary `++`/`--` 分支，第 172-186 行）
复现：
```c
int main(void) { const int c = 1; c++; return 0; }
```
期望：诊断 "increment of read-only variable"（§6.5.16.2p3，经 §6.5.3.1 的赋值语义）。
实际：`checkUnary` 的 `++`/`--` 分支检查了 isLvalue 与算术类型，但不检查 `quals.const`。

---

## 组 E：成员访问与逻辑与的类型约束

### neg/expr/member_struct_arrow
阶段：Sema（表达式检查）
文件：`C23/Sema/Expr.lean`（checkMember 第 419-436 行）+ `C23/Sema/ExprOps.lean`（pointeeOf 第 53-56 行）
复现：
```c
struct S { int f; };
int main(void) { struct S s; return s->f; }
```
期望：诊断 "'->' base operand is not a pointer"（§6.5.2.3p2：`->` 的操作数必须是指向结构/联合的指针）。
实际：编译成功。`pointeeOf` 对非指针类型返回原类型（恒等），`s->f` 的 `recTy` 仍是 struct，成员查找照常成功。

### neg/expr/binop_struct_land
阶段：Sema（表达式检查）→ 后端
文件：`C23/Sema/ExprOps.lean`（checkBinary 第 158-159 行）
复现：
```c
struct S { int f; };
int main(void) { struct S s; return s && 1; }
```
期望：诊断 "invalid operands to '&&'"（§6.5.14p2：逻辑与的两个操作数必须是标量）。
实际：Sema 通过（`checkBinary` 的 logAnd/logOr 分支直接 `toBool` 两个操作数，不检查 isScalar；
对照：`checkUnary` 的 `!` 分支第 153 行有 isScalar 检查），到后端 lowering 才以
`internal: expected scalar type` 崩溃。

---

## 组 F：预处理宽容路径

### neg/pp/macro_paste_at_end
阶段：预处理（宏替换）
文件：`C23/PP/Macro.lean`（substBody 第 154-159 行）
复现：
```c
#define P(x) x##
int y = 1;
```
期望：诊断 "## cannot appear at end of macro body"（§6.10.5.1p4：## 的两端都必须是形参）。
实际：`substBody` 对位于宏体末尾的 `##` 走 "lenient" 分支静默跳过（源码注释自认 lenient）。

### neg/pp/macro_paste_at_start
阶段：预处理（宏替换）
文件：`C23/PP/Macro.lean`（substBody 第 160-168 行）
复现：
```c
#define P(x) ##x
int y = 1;
```
期望：诊断 "## cannot appear at start of macro body"（§6.10.5.1p4）。
实际：编译成功。`substBody` 在 `out` 为空时直接把粘贴单元整体作为输出（第 164-165 行），不报错。

### neg/pp/macro_stringize_nonparam
阶段：预处理（宏替换）
文件：`C23/PP/Macro.lean`（substBody 第 145-153 行）
复现：
```c
#define STR(x) #y
int x = 1;
```
期望：诊断 "'#' is not followed by a macro parameter"（§6.10.5.1p1：# 后必须跟形参名）。
实际：编译成功。`substBody` 在 `argIndex` 返回 none 时把 `#` 原样推入输出继续扫描，不报错。

### neg/pp/macro_duplicate_param
阶段：预处理（宏定义）
文件：`C23/PP/Directive.lean`（parseParams 第 164-187 行）
复现：
```c
#define DUP(a, a) a
int x = 1;
```
期望：诊断 "duplicate macro parameter name 'a'"（§6.10.5p6：形参名不得重复）。
实际：编译成功。`parseParams` 逐个收集参数名，不检查 `acc` 中是否已存在同名参数。

### neg/pp/if_defined_no_arg
阶段：预处理（条件包含）
文件：`C23/PP/Directive.lean`（replaceDefined 第 249-267 行）
复现：
```c
#if defined
#endif
int main(void){return 0;}
```
期望：诊断 "'defined' must be followed by an identifier"（§6.10.2p3：defined 后必须是标识符或 `(标识符)`）。
实际：编译成功。`replaceDefined` 在 `defined` 后无标识符时把 `defined` 原样保留（第 265-266 行），
随后被 `#if` 求值器当作普通宏名求值为 0，无诊断。

### neg/pp/has_include_no_arg
阶段：预处理（条件包含）
文件：`C23/PP/Directive.lean`（replaceHas 第 274-306 行）
复现：
```c
#if __has_include
#endif
int main(void){return 0;}
```
期望：诊断 "__has_include must be followed by (header-name)"（§6.10.2p4：`__has_include` 后必须带 `(<header-name>)`）。
实际：编译成功。`replaceHas` 只在 `__has_include` 后紧跟 `(` 时才处理（第 279-280 行），
否则把 `__has_include` 标识符原样保留，被 `#if` 求值器当作 0，无诊断。

---

## 组 G：词法转义范围检查缺失

`C23/Lex/Literal.lean` 的 `parseOctEsc`（第 331-339 行）与 `parseHexEsc`（第 300-312 行）
接受任意大小的值；`charValue`（第 427-445 行）对 plain 编码用 `% 256` 静默截断。

### neg/lex/escape-octal-range
阶段：词法
文件：`C23/Lex/Literal.lean`（parseOctEsc）
复现：
```c
char c = '\777';
```
期望：诊断 "octal escape sequence out of range"（§6.4.4.4p3：八进制转义的值不得超过 255）。
实际：编译成功。`parseOctEsc` 读满 3 个八进制数字得 511，`charValue` 用 `% 256` 截断为 255。

### neg/c23/lex_char_hex_escape_out_of_range
阶段：词法
文件：`C23/Lex/Literal.lean`（parseHexEsc / charValue）
复现：
```c
int x = '\x1100';
```
期望：诊断 "hex escape sequence out of range"（§6.4.4.4p2：字符常量中转义的值不得超过 8 位）。
实际：编译成功。`parseHexEsc` 无上限检查，`charValue` 对 plain 编码用 `% 256` 截断为 0。

### neg/lex/ucn-reserved-char
阶段：词法
文件：`C23/Lex/Literal.lean`（parseUcn）
复现：
```c
char c = '\u0041';
```
期望：诊断 "universal character name designates a reserved character"（§6.4.3p2：UCN 不得指名 00A0 以下且非 0024/0060/0065 的字符）。
实际：编译成功。`parseUcn` 只检查 ≤ 0x10FFFF 且非代理区，不检查 §6.4.3p2 的保留区。

### neg/lex/ucn-reserved-string
阶段：词法
文件：`C23/Lex/Literal.lean`（parseUcn）
复现：
```c
const char *s = "\u0041";
```
期望：诊断 "universal character name designates a reserved character"（§6.4.3p2）。
实际：编译成功。同 `neg/lex/ucn-reserved-char`（字符串字面量与字符常量共用同一 UCN 解析路径）。

---

## 组 H：constexpr 限定符检查缺失

### neg/c23/constexpr_function
阶段：Sema（声明检查）
文件：`C23/Sema/Stmt.lean`（checkFunctionDef 第 189-198 行）
复现：
```c
constexpr int f(void){return 1;}
int main(void){return f();}
```
期望：诊断 "constexpr cannot be applied to a function"（§6.7.2p1：constexpr 只能修饰对象声明）。
实际：编译成功。`checkFunctionDef` 只使用 `info.storage`/`info.isInline`/`info.noreturn`，
从不检查 `info.constexpr`。

### neg/decl/constexpr-no-initializer
阶段：Sema（声明检查）
文件：`C23/Sema/Decl.lean`（fileObject 第 399-426 行）
复现：
```c
constexpr int n;
```
期望：诊断 "constexpr object requires an initializer"（§6.7.2p5）。
实际：编译成功。`constexpr` 只在 `blockObject`（第 449-460 行）处理；
文件作用域声明走 `fileObject`，完全忽略 `info.constexpr`，被当作普通 tentative 定义接受。

---

## 按文件汇总

| 文件 | 测试数 | 测试 id |
|---|---|---|
| `C23/Sema/Env.lean`（declareOrd） | 11 | conflict-object-function, conflict-return-type, conflict-types-function, conflict-types-object, redef-function, redef-object, redef-typedef-conflict, dup-object-block, dup-enumerator, dup-parameter, dup-parameter-body |
| `C23/Sema/Decl.lean`（fileObject/blockObject/applyDerivedFull/declareEnum/typedef 分支） | 12 | incomplete-void-object, incomplete-object-file, incomplete-object-local, incomplete-parameter, array-of-void, array-size-float, static-vla, function-returns-array, function-returns-function, constexpr-no-initializer, redef-typedef-conflict, dup-enumerator |
| `C23/Sema/Stmt.lean`（checkFunctionDef） | 6 | redef-function, conflict-return-type, conflict-types-function, conflict-types-object, dup-parameter, dup-parameter-body, incomplete-parameter, constexpr-function |
| `C23/Sema/Expr.lean`（checkAssign/checkCompoundAssign/checkUnary/checkMember） | 8 | assign-const-object, assign_const_var, assign_const_array, assign_const_deref, assign_const_member, assign_const_ptr, incdec_const, member_struct_arrow, incomplete-deref |
| `C23/Sema/ExprOps.lean`（checkBinary/pointeeOf） | 2 | binop_struct_land, member_struct_arrow |
| `C23/PP/Macro.lean` | 3 | macro_paste_at_end, macro_paste_at_start, macro_stringize_nonparam |
| `C23/PP/Directive.lean` | 3 | macro_duplicate_param, if_defined_no_arg, has_include_no_arg |
| `C23/Lex/Literal.lean` | 4 | escape-octal-range, lex_char_hex_escape_out_of_range, ucn-reserved-char, ucn-reserved-string |

## 建议的修复任务拆分

1. **Sema 重声明检查**（覆盖组 A 全部 11 个测试）：在 `declareOrd` 调用点（或其包装
   `declareChecked`）加入同作用域兼容性比较；`fileObject`/`checkFunctionDef` 补 `fileSyms`
   的 defined/类型比较。一个任务可覆盖 11 个测试。
2. **Sema 完整性与数组/函数类型约束**（组 B + C，10 个测试）：`fileObject`/`blockObject`/
   形参处补 `sizeOf?` 检查；`applyDerivedFull` 补数组元素、数组大小、VLA 存储期、函数返回类型检查。
3. **Sema const/赋值约束**（组 D，7 个测试）：`checkAssign`/`checkCompoundAssign`/`++`/`--`
   补 `quals.const` 检查。
4. **Sema 表达式杂项**（组 E，2 个测试）：`checkBinary` logAnd/logOr 补 isScalar；
   `checkMember` 补 `->` 操作数必须为指针。
5. **PP 严格化**（组 F，6 个测试）：`substBody` 的 `##` 位置与 `#` 非形参报错、
   `parseParams` 重复形参、`replaceDefined`/`replaceHas` 无实参报错。
6. **词法转义范围**（组 G，4 个测试）：`parseOctEsc`/`parseHexEsc` 补 ≤255（字符常量）检查、
   `parseUcn` 补 §6.4.3p2 保留区检查。
7. **constexpr 检查**（组 H，2 个测试）：函数声明拒绝 `constexpr`；`fileObject` 补
   constexpr 分支（必须有初始化器）。

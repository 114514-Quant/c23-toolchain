# W4-TRI-R3C — 第 3 轮分诊报告：_BitInt/枚举、varargs、调用约定与基本类型

对象：SNAP-8 混合模式（c23cc 编译测试、链接 clang 编译的 libc，`--cc c23cc --libc host`）下
26 个未覆盖失败测试的根因分析。本任务只写报告，不改任何代码。

方法：`python3 scripts/run_tests.py --cc c23cc --libc host -v --filter '<id>'` 逐个复现；
用 `./.lake/build/bin/c23cc --emit-ir` / `-S` 查看中间结果；对每个测试写 ≤15 行最小复现程序，
在 /tmp/tri 用最小程序验证了关键假设（位宽截断、自增回绕、栈参数、va_start 偏移、负零符号）。

根因总览：26 个失败归并为 9 个独立根因（A–I）：

- **A**：`C23/IR/LowerMonad.lean` 的 `irTyOf` 把 `_BitInt(N)` 折叠成按存储字节的 IR 类型
  （1 字节→i8、2→i16、4→i32），`C23/IR/LowerExpr.lean` 的 `emitConv` 只按 size 决定
  trunc/sext/zext，整数运算也直接发 i16/i32 指令——全程没有按 N 位掩码。
- **B**：`C23/Sema/Expr.lean` 把一元 `-x` 检查为 `0 - x`（0 为 int）：_BitInt 被提升成 int
  （§6.5.3.3 要求一元 `-` 不提升 _BitInt）；浮点 `0.0 - 0.0 = +0.0` 丢失负零符号。
- **C**：`C23/Sema/Expr.lean:64` 整数常量类型选择的 .bitInt 分支对无符号 uwb 后缀也从宽度 2 开始搜索。
- **D**：`pushStackArg`（`C23/CG/ABI.lean`）对非 long double 标量一律 intReg v 取整数值再 push，
  第 9 个及以后的 float/double 参数（SSE 类，需溢出到栈）传丢或直接报错。
- **E**：`lowerVaStart` 把 overflow_arg_area 设为 incoming(16 + nStk)，多加 16 字节，
  前两个栈槽里的变参被跳过。
- **F**：`C23/Sema/Decl.lean:169` 把 `__builtin_va_list` 定为单个 struct，而 ABI 契约
  （`C23/Core/Types.lean:297` 的 `CType.vaList`）是 struct __va_list_tag[1] 数组，无退化。
- **G**：条件运算符同型窄类型不提升（condResultType）。
- **H**：convertCast 无 pointer→bool 分支，(bool)ptr 走 ptrToInt 截断。
- **I**：浮点后缀 ++/-- 的下降返回新值而非旧值。

---

### lang/bitint_enum/bitint_bitops
- 阶段：IR 下降 / 代码生成（整数运算位宽）
- 现象：unsigned _BitInt(20) u = 0x12345uwb; ~u 得 4294892730（2^32-1-74565），期望 974010（2^20-1-74565）；u << 4 得 1193040，期望 144464。
- 根因：A——按 32 位存储宽度取反/移位，未掩码到 20 位。
### lang/bitint_enum/bitint_cast_chain
- 阶段：IR 整数转换
- 现象：(unsigned _BitInt(13))0xFFFFFFFFuwb 得 65535，期望 8191。
- 根因：A——窄化转换按存储宽度（16 位）截断，未按 13 位截断。
### lang/bitint_enum/bitint_cond
- 阶段：IR 初始化转换
- 现象：unsigned _BitInt(13) w = 100000; 得 34464，期望 2^13 回绕值 1696。
- 根因：A——初始化转换 mod 2^16 而非 mod 2^13。
### lang/bitint_enum/bitint_convert
- 阶段：IR 整数转换
- 现象：(unsigned _BitInt(13))100000 → 34464（期望 1696）；_BitInt(1) 的 1/2/3 输出 1 2 3（期望 1 0 1）。
- 根因：A——同 bitint_cond；_BitInt(1) 未按 mod 2 回绕。
### lang/bitint_enum/bitint_generic_static
- 阶段：Sema（_Static_assert / _Generic）
- 现象：_Generic(1uwb, unsigned _BitInt(1): 1, default: 0) 的 _Static_assert 失败。
- 根因：C——1uwb 被定为 unsigned _BitInt(2)，_Generic 匹配 unsigned _BitInt(1) 失败。
### lang/bitint_enum/bitint_incdec
- 阶段：IR/代码生成（++/-- 回绕）
- 现象：unsigned _BitInt(10) u = 1023; u++ 后 u = 1024，期望 0。
- 根因：A——自增结果存回 i16 槽位，未按位宽回绕。
### lang/bitint_enum/bitint_sizeof_expr
- 阶段：Sema（一元 `-` 的类型）
- 现象：_BitInt(13) a; sizeof(-a) 得 4，期望 2。
- 根因：B——-a 降级为 0 - a，与 int 运算后类型变 int。
### lang/bitint_enum/bitint_struct_array
- 阶段：结构体成员运算回绕
- 现象：struct { unsigned _BitInt(13) a; } s; s.a = 8191; s.a++ 得 8192，期望 0。
- 根因：A——成员自增同样未按 13 位回绕。
### lang/bitint_enum/bitint_u13_nopromote
- 阶段：Sema/IR（_BitInt 不提升 + 回绕）
- 现象：unsigned _BitInt(13) 的 ++/--/+=/-=/<</>>= 全部不按 2^13 回绕（u = 8191; u << 1 得 16382，期望 8190）。
- 根因：A——同 bitint_incdec。
### lang/bitint_enum/bitint_wb_types
- 阶段：Sema（字面量类型）
- 现象：_Static_assert(_Generic(-1wb, _BitInt(2): 1, default: 0)) 失败。
- 根因：B——-1wb 被降级为 0 - (1wb)，0 是 int，常规算术转换把结果类型变成 int，不再是 _BitInt(2)。
### lang/bitint_enum/bitint_width1
- 阶段：IR 运算位宽
- 现象：unsigned _BitInt(1) x = 1uwb; x + 1uwb 得 2，期望 0（mod 2）。
- 根因：A——按 8 位存储宽度运算，未按 1 位回绕。
### lang/func_abi/farg_12double
- 阶段：函数 ABI（栈上传参）
- 现象：第 9 个及以后的 double 参数（溢出到栈）传丢/编译报错 float immediate used as integer。
- 根因：D——pushStackArg 对 SSE 类标量走整数推送路径。
### lang/func_abi/farg_9double
- 阶段：函数 ABI（栈上传参）
- 现象：dsum9(1..9) 期望 285，得 204——恰好缺第 9 个参数的贡献，即栈上第 9 个 double 没传到。
- 根因：D——pushStackArg 对 SSE 类标量走整数推送路径。
### lang/func_abi/farg_float9
- 阶段：函数 ABI（栈上传参）
- 现象：第 9 个及以后的 double 参数（溢出到栈）传丢/编译报错 float immediate used as integer。
- 根因：D——pushStackArg 对 SSE 类标量走整数推送路径。
### lang/types_float/f_arith_assign
- 阶段：IR 下降（浮点 ++/--）
- 现象：float f = 1.5f; f++ == 1.5f 得 0（f++ 表达式的值是自增后的 2.5）。
- 根因：I——浮点后缀 ++/-- 的下降把旧值寄存器与新值混淆。
### lang/types_float/neg_zero
- 阶段：Sema 常量折叠 / 一元负号
- 现象：double nz = -0.0; 位模式是 0x0（+0.0）；1.0/nz 得 +inf（期望 -inf）。
- 根因：B 的浮点版——-0.0 字面量与 -z 都经 0 - x 折叠，0.0 - 0.0 = +0.0，负零符号位丢失。
### lang/types_int/bool_print
- 阶段：Sema（cast 到 bool）
- 现象：(bool)ptr 得到指针低字节（如 42/5），期望 1（非空指针为真）。
- 根因：H——convertCast 没有 pointer→bool 分支，(bool)ptr 走 ptrToInt 截断。
### lang/types_int/ternary_promote_run
- 阶段：Sema（条件运算符结果类型）
- 现象：sizeof(1 ? c : (char)2) 得 1 而非 4。
- 根因：G——condResultType 在两分支同型时直接返回该类型，未做整数提升。
### lang/varargs/many_doubles
- 阶段：函数 ABI（栈上 double 传参）
- 现象：9 个 double 参数溢出 1 个到栈上即触发编译错误 float immediate used as integer；8 个以内正常。
- 根因：D——pushStackArg 对 SSE 类标量走整数推送路径。
### lang/varargs/many_doubles_stack
- 阶段：函数 ABI（栈上 double 传参）
- 现象：9 个 double 参数溢出 1 个到栈上即触发编译错误 float immediate used as integer；8 个以内正常。
- 根因：D——pushStackArg 对 SSE 类标量走整数推送路径。
### lang/varargs/many_ints
- 阶段：变参栈偏移
- 现象：sum11(1, 2..11)（5 寄存器 + 5 栈 int）得 51 而非 66——栈上第 1、2 个变参（7、8）被跳过。
- 根因：E——lowerVaStart 的 overflow_arg_area 比真实栈参数区高 16 字节。
### lang/varargs/mixed_stack
- 阶段：变参栈偏移（混合类型）
- 现象：第 6 个 int 变参丢失，同因。
- 根因：E——同 many_ints。
### lang/varargs/stack_doubles
- 阶段：函数 ABI（栈上 double 传参）
- 现象：9 个 double 参数溢出 1 个到栈上即触发编译错误 float immediate used as integer；8 个以内正常。
- 根因：D——pushStackArg 对 SSE 类标量走整数推送路径。
### lang/varargs/stack_ints
- 阶段：变参栈偏移
- 现象：栈上 int 变参从第 3 个栈槽才开始读，前两个栈槽被跳过。
- 根因：E——同 many_ints。
### lang/varargs/va_copy
- 阶段：Sema（va_list 类型）
- 现象：va_copy.c:19:14: error: incompatible types in assignment（va_list 实参传给 va_list* 形参）。
- 根因：F——__builtin_va_list 在 Sema/Decl.lean 定为单个 struct，而 ABI 契约是 struct __va_list_tag[1] 数组，va_list 实参不发生数组→指针退化。
### lang/varargs/va_list_forward
- 阶段：变参栈偏移（va_list 转发）
- 现象：转发后的 va_list 从第 3 个栈槽开始读，第 6 个变参丢失。
- 根因：E——同 many_ints。

## 按文件汇总

| 文件 | 根因 | 涉及测试 |
|---|---|---|
| CIR/LowerMonad.lean（irTyOf）+ CIR/LowerExpr.lean（emitConv/整数运算） | A：_BitInt(N) 折叠为存储宽度 IR 类型，无 N 位掩码 | 8 个 bitint_* 测试 |
| CIR/LowerExpr.lean（postInc/postDec 浮点路径） | I：浮点后缀 ++/-- 返回新值 | farith_assign |
| ABI.lean（pushStackArg） | D：SSE 类栈参数走整数推送路径 | farg_9double, farg_12double, farg_float9, many_doubles, many_doubles_stack, stack_doubles |
| ABI.lean（lowerVaStart） | E：overflow_arg_area 偏移多加 16 字节 | many_ints, stack_ints, mixed_stack, va_list_forward |
| Sema/Decl.lean（`__builtin_va_list` 类型）+ Core/Types.lean | F：va_list 定义为 struct 而非 struct 数组，无退化 | va_copy |
| Sema/Expr.lean（condResultType） | G：条件运算符同型窄类型不提升 | 1 个 |
| Sema/Expr.lean（convertCast 无 pointer→bool 分支） | H：(bool)ptr 走 pointer→int 截断 | 1 个 |

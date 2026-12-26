# [PH2-REV-CG] 交叉审校报告：代码生成、ABI、汇编器与链接器

审校范围：PH2-CODEGEN-P0、PH2-ABI-P0、PH2-ASM-EXT、PH2-ASM-CG、PH2-LINK-TLS 五项任务合并到 main（ca227dd）的改动，重点核对 System V AMD64 ABI 边界语义（变参调用、聚合类型传参、栈参数对齐、%al 约定、va_arg 读取）、新增指令编码与 GNU as 的一致性、TLS 偏移与重定位。所有结论均以 clang 15（`tests/oracle_rt` 下的 oracle 编译路径）作为参照实现验证：每个复现测试先在 clang 下得到与 GCC/glibc/clang ABI 一致的期望值，再在 c23cc 下运行确认偏差。复现测试位于 `tests/c/p2/review/cg/`，共 11 项，全部通过 clang oracle 校验（11/11 ok），其中 10 项在 c23cc 下失败（1 项为正向对照，见 §4）。

## 1. F1（主要缺陷）：变参调用中聚合类型被强制按 MEMORY 类传递

**症状**：c23cc 对变参（variadic）调用中的所有聚合类型实参一律走栈（MEMORY 类），而 psABI 规定小聚合（≤16 字节，可按 eightbyte 分类）在变参调用中同样用寄存器传递，且计入 %al 的 SSE eightbyte 计数。这造成双向不兼容：c23cc 调用遵循真实 ABI 的被调方（手写汇编或 clang 编译的目标）读不到寄存器里的实参；反之真实 ABI 调用方传给 c23cc 的 `va_arg(ap, struct)` 也读不到。

**证据**：
- `rv_variadic_struct_gp_regs`：`val(struct S2{long a,b} s={40,2})`，汇编被调方按真实 ABI 从 `%rsi`/`%rdx` 读两个 eightbyte，期望 42；c23cc 把结构体压栈，寄存器里是垃圾。
- `rv_variadic_struct_float_regs`：`struct SD{int i;double d}`，被调方 `cvttsd2si %xmm0` + `%esi`，期望 42；c23cc 失败。
- `rv_variadic_struct_all_sse`：`struct F4{float x4}` 占满 `%xmm0`/`%xmm1`，期望 42；c23cc 失败。
- `rv_variadic_al_sse_count`：`val(1, s, 5.0)` 中 s 为 SD（1 个 GP + 1 个 SSE eightbyte），真实 ABI 下 `%al`=2；c23cc 给 1（它把 s 记为 MEMORY，不计 SSE）。
- `rv_va_arg_struct_gp` / `rv_va_arg_struct_sse` / `rv_va_arg_struct_all_sse`：汇编调用方按真实 ABI 把结构体放进寄存器（含 %al=1/2），C 被调方 `va_arg(ap, struct)` 读出垃圾（如打印 2054877402 而非 4207）。

**标准/参照**：psABI x86-64 §3.2.3（参数分类）对变参与非变参调用一视同仁地分类聚合类型；§3.5.7 规定 `%al` 寄存器包含变参调用中使用的 SSE 寄存器数量——clang/GCC 对寄存器内传递的聚合 eightbyte 同样计数。C23 7.16 只约束 `va_arg` 的类型兼容性，不改变调用约定。

**疑似位置**：`C23/CG/ABI.lean` 的 `placeArgs`——其中 `| .agg _ i => if variadic then [] else eightbyteCls i` 在变参分支直接把聚合类清空（退化为 MEMORY），而非沿用 `eightbyteCls` 的分类结果；`%al` 的计算（同文件或 `lowerCall`）因此少计了这些 eightbyte。

## 2. F2：结构体类型上的 `__attribute__((aligned(16)))` 被忽略

**症状**：`struct A16{long a,b} __attribute__((aligned(16)))` 作为栈参数传递时，c23cc 按 8 字节对齐摆放。9 个 int 之后（栈参数区偏移 24 处），A16 落在偏移 24；clang/GCC 按 psABI §3.2.3 step 7（栈参数对齐到自身对齐）放在偏移 32。汇编被调方从真实 ABI 位置 `40(%rsp)` 读首成员，c23cc 下读到第二个成员（7 而非 2054877402 之外的期望值 42）。

**根因确认**：`rv_alignof_attr16` 直接打印 `_Alignof(struct A16)`：clang/GCC 报 16，c23cc 报 8——属性在类型对齐计算中被丢弃，ABI 层用错误的对齐做栈参数布局。注意 long double（自然对齐 16）的栈参数 c23cc 是正确对齐的（见 §4 对照测试），说明缺陷仅在 GNU 属性到类型对齐的通路，而非栈布局算法本身。

**疑似位置**：GNU 属性解析/类型对齐合并处（Sema 的 attribute 处理或 `C23/Type` 的对齐字段），以及 `C23/CG/ABI.lean` 中取参数对齐的路径。

## 3. F3（F1 的另一面）：`va_arg` 对聚合类型只读溢出区

`va_arg(ap, struct S2)` 在 c23cc 中无条件从 overflow arg area 读取。这与它自己的调用方（把聚合压栈）自洽，因此纯 c23cc 程序可正常工作；但与真实 ABI 不兼容——寄存器里的聚合实参读出垃圾。psABI §3.5.7 要求 `va_arg` 的寄存器保存区路径同样能按分类取回聚合类型。修复 F1 时需同步修 `va_arg` 的聚合分支（同一文件 `C23/CG/ABI.lean` 或其 va_arg lowering），否则调用方/被调方修复不对称。

## 4. 正向对照（非缺陷）

`rv_stack_align_ld`：`f9l(1..9, 1.0L)` 中 long double 栈参数被 c23cc 正确对齐到 16 字节边界（被调方校验 16 字节处 0x3FFF8000_00000000 的符号位模式），c23cc 通过。保留该测试作为对照：证明栈参数对齐机制本身工作，F2 的偏差确实源于属性对齐丢失。

## 5. 报告级备注（未建测试）

- **`movq sym@tpoff, %reg` 编码分歧**：c23cc 汇编器把该形式当作 mov-imm 编码为 `48 c7 c1 imm32`，GNU as 编码为内存加载 `48 8b`。两者都产生 R_X86_64_TPOFF32 重定位且链接后语义等价（imm32 字段承载重定位），但与 GAS 不一致，且 `c7 /r` 的 imm32 符号扩展范围与 `8b /r` 的寻址能力不同，可能影响 TLS 偏移超出范围的场景。属 PH2-ASM-EXT/PH2-ASM-CG 范围，建议对齐 GAS。
- **扩展内联汇编不可达**：带约束/操作数的 asm 语句在 Sema/IR 层被 stub 拒绝（`C23/Sema/Asm.lean`、`C23/IR/LowerAsm.lean`），PH2-ASM-EXT 的编码工作无法经 C 前端触达，只能经汇编文件路径验证。
- **`.rodata` 简写与 GNU as 不兼容**：c23cc 自带的汇编器接受把段名当伪指令用的简写（如第 2 行直接写 `.rodata`），GNU as 报 `unknown pseudo-op: '.rodata'`，标准写法是 `.section .rodata`。本任务测试的 `aux/rv_va_arg_caller_sse.s`、`aux/rv_va_arg_caller_sse2.s` 已改为 `.section .rodata`；`aux/` 下其余 `.s` 只用了 GNU as 认可的 `.text` 简写，无此问题。该简写接受行为疑似位于 `Asm/Parse.lean` 的段伪指令解析，不归本任务修，建议对齐 GNU as（拒绝或告警）。
- **内部汇编器不支持 SSE3+**：`haddps` 等被拒（复现过程中遇到，已改用 SSE2 重写测试）；PH2-ASM-EXT 若声称新增 SSE3 编码，需确认经哪条路径验证。

## 6. 复现测试清单（tests/c/p2/review/cg/）

| 测试 | 验证点 | clang | c23cc |
|---|---|---|---|
| rv_variadic_struct_gp_regs | 变参聚合走 GP 寄存器 | 42 | FAIL |
| rv_variadic_struct_float_regs | 变参聚合 GP+SSE 分类 | 42 | FAIL |
| rv_variadic_struct_all_sse | 变参聚合全 SSE（xmm0/xmm1） | 42 | FAIL |
| rv_variadic_mixed_regs | 变参标量混合寄存器 | 42 | FAIL |
| rv_variadic_al_sse_count | %al 计入聚合 SSE eightbyte | 2 | FAIL |
| rv_va_arg_struct_gp | va_arg 读寄存器中的 GP 聚合 | 4207 | FAIL |
| rv_va_arg_struct_sse | va_arg 读寄存器中的 GP+SSE 聚合（%al=1） | 42 | FAIL |
| rv_va_arg_struct_all_sse | va_arg 读全 SSE 聚合（%al=2） | 42 | FAIL |
| rv_stack_align_struct16 | aligned(16) 结构体栈参数对齐 | 42 | FAIL |
| rv_alignof_attr16 | _Alignof 尊重 aligned 属性 | 16 | FAIL |
| rv_stack_align_ld | 对照：long double 栈参数对齐 | 通过 | 通过 |

（表中测试名为文件名去 `rv_` 前缀的简称，实际文件以 `rv_` 开头；期望值均经 clang oracle 路径验证与 GCC/psABI 一致。）

## 7. 结论

PH2-CODEGEN-P0 与 PH2-ABI-P0 的非变参聚合分类、位域分类、union/long double 成员分类、标量变参 %al 等此前验证过的路径均正确；核心缺陷集中在变参×聚合的交叉路径（F1/F3，同一处 `placeArgs` 分支）与 GNU aligned 属性→类型对齐→栈参数布局的通路（F2）。PH2-ASM-EXT、PH2-ASM-CG、PH2-LINK-TLS 的编码与重定位抽查（含 TLS tpoff 形式）未发现语义错误，仅记录与 GAS 的编码分歧一处。建议优先修复 `C23/CG/ABI.lean` `placeArgs` 的变参聚合分支并同步 `va_arg`，其次打通 aligned 属性到类型对齐。

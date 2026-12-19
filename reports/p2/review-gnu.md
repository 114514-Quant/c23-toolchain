# PH2-REV-GNU 复审报告：GNU 扩展（语句表达式 / typeof / alignof / tcp / choose_expr / asm / attribute）

范围：复审 5 个已验收任务 PH2-GNU-EXPR、PH2-GNU-ATTR、PH2-ASM-FE、PH2-ASM-CG、PH2-TEST-GNU
的对外语义（以 GCC/x86-64 为基准），并补一组回归/缺陷测试 `tests/c/p2/review/gnu/`（16 个）。
方法：每个疑点先用最小程序在 c23cc 上复现，再用 clang 15（oracle_rt，freestanding）确认 GCC 语义
（本机无 gcc；`__builtin_types_compatible_p`/`__builtin_choose_expr`/语句表达式在 clang 与 GCC 语义一致，
`%= %b0 %w0 %k0 %h0` 等 asm 模板转义亦同）。

## 结论一览

| 任务 | 状态 | 发现 |
| --- | --- | --- |
| PH2-GNU-EXPR | 有缺陷 | `__builtin_types_compatible_p` 对限定符/数组/聚合/函数指针类型错误或拒绝；`__builtin_choose_expr` 统一分支类型、接受非常量条件 |
| PH-GNU-ATTR（PH2-GNU-ATTR） | 待复审 | 任务未验收（ELEC-538），按 issue 约定推迟；已备好位置/忽略规则测试 r16 |
| PH2-ASM-FE | 阻塞 | `C23/Sema/Asm.lean` 仍是 stub，拒绝一切 asm 语句；解析器已就绪（spec-lock MAN15） |
| PH2-ASM-CG（PH2-ASM-CG） | 有缺陷 | CG 完成度高，但操作数寄存器池只有 5 个，6 个活跃寄存器操作数无法分配 |
| PH-GNU-TEST（PH2-TEST-GNU） | 有缺陷 | conf 套件 3 个测试断言了与 GCC 不符的语义（详见下文） |

---

## 1. `__builtin_types_compatible_p`（PH2-GNU-EXPR）

实现方式是把内建降级为「复合字面量 + `_Generic`」（`C23/IR/LowerGnu.lean`），复合字面量的类型
取两个操作数类型之一。三个后果：

1. **顶层限定符被当作不同类型**。GCC 语义：比较前先去顶层限定（"the unqualified versions of
   the types"），`(int, const int)` = 1；指向类型的限定符不影响（`(char *, const char *)` = 0）。
   c23cc 对全部带限定符的比较返回 0（`r01_tcp_qual` 实测输出 0，期望 3）。
   复现：`__builtin_types_compatible_p(int, const int)` → 0（应 1）。
2. **数组/聚合/void 类型直接编译失败**：复合字面量初始化聚合对象被拒绝
   （"invalid initializer for an aggregate object"）。GCC：`(int[5], int[5])` = 1、
   `(int[], int[5])` = 1（不完整数组与补全后兼容）、`(struct S, struct S)` = 1、`(void, void)` = 1。
   见 `r02_tcp_arrays`、`r03_tcp_aggregate`。
3. **函数指针类型可以**（标量，复合字面量可用）：`r04_tcp_funcptr` 通过，作为回归保护保留。

建议：不要用复合字面量降级，改为在 Sema/IR 里直接比较规范化后的类型（去顶层限定、
数组按元素+长度、聚合按结构等价），或至少对非标量类型走一条不经过复合字面量的路径。

## 2. `__builtin_choose_expr`（PH2-GNU-EXPR）

1. **分支类型被统一**。GCC：只保留被选中分支的类型，两个分支类型可以不同
   （`__builtin_choose_expr(1, 1, "x")` 类型是 int）。c23cc 降级为条件表达式，分支类型统一，
   `r05_choose_type` 编译失败（"incompatible conditional operand type"）。
   另外 `sizeof(__builtin_choose_expr(1, 1, 1L))` 应为 4（int），统一后变 8。
2. **条件接受非常量表达式**。GCC 要求整型常量表达式（"first argument ... must be an integer
   constant expression"）；c23cc 接受任意条件（`r06`，MODE compile-fail，GCC/clang 都拒绝）。
   `doc/extensions.texi` 已把这一点记为已知差异，但按 GCC 语义这是硬错误，建议改为诊断。

## 3. asm 语句（PH2-ASM-FE / PH2-ASM-CG）

- **FE 仍是 stub**：`C23/Sema/Asm.lean` 的 `checkAsmStmt` 一律
  `semaFail "asm statements are not supported yet"`。解析器已能解析 asm 语法
  （spec-lock MAN15：`::`、裸 clobber、`I` 约束、`%=` 编号），但语义/降级/CG 全链路不可达。
  `tests/c/p2/gnu/asm/**` 的 11 个测试与本次新增的 r11–r15 全部因此编译失败。
  这是 asm 复审的唯一阻塞项；ELEC-539 未验收，符合 wakeup 事实。
- **CG 层（PH2-ASM-CG，已验收）**：`C23/CG/InlineAsm.lean` 覆盖了修饰符
  `%b/%w/%k/%q/%h`、命名操作数、内存/XMM 操作数、clobber、`%=`，单元测试
  `Tests/Unit/P2/INLINEASM.lean` 亦全。一个真实缺口：**操作数寄存器池只有 5 个**
  （`asmRegPool := [.rax, .rcx, .rdx, .rsi, .rdi]`，r10/r11 留作溢出暂存）。
  x86-64 有 10+ 个可用 GPR，GCC 可以分配 6 个活跃寄存器操作数；c23cc 第 6 个操作数
  无法分配。`r14_asm_regpool`（6 个 `r` 约束操作数求和）在 GCC 下可运行，c23cc 会失败。
  建议：把 `rbx`、`r8`、`r9` 纳入池（callee-saved 的 `rbx` 需要进入函数序言保存/恢复），
  或实现操作数溢出到栈。

## 4. 其余 GNU 表达式扩展（PH2-GNU-EXPR，通过）

- 语句表达式 `({ ... })`：控制流（goto/break/continue/return/switch、末尾标号、嵌套）
  与求值语义（最后一个表达式语句只求值一次、短路、聚合结果、数组退化）全部符合 GCC，
  `r07_stmtexpr_ctrl`、`r08_stmtexpr_eval` 通过。
- `typeof`/`__typeof__`/`__typeof_unqual__`：操作数不求值、数组保留数组类型、
  字符串字面量 `char[N+1]`，`r09_typeof` 通过（clang 15 不认 `__typeof_unqual__`，
  该测试在本机 oracle 报 unsupported，gcc 13 可验证）。
- `__alignof__`/`__alignof`：取表达式类型的对齐、`_Alignas` 提升后的具名对象对齐、
  x86-64 各类型对齐（long double 16），`r10` 通过。

## 5. conf 套件断言错误（PH2-TEST-GNU）

以下 3 个测试的 `.expected`/注释与 GCC 语义不符，建议随对应修复一起改（未动，Leader 决定）：

1. `libc_conf/asm07_imm`（`tests/c/p2/gnu/conf/asm07_imm.c`）：用 `"I"` 约束传立即数。
   GCC 的 `"I"` 只接受 32 位有符号立即数（用于 64 位指令时）；测试把 `"I"` 当作
   "任意立即数" 使用，GCC 13 会拒绝。测试应改用 `n`/`J` 或把立即数放进寄存器。
2. `asm10_labels` 的 `%= ` 期望值依赖具体编号（GCC 不保证从 0 开始），只应断言
   "同一实例内一致、不同实例不同"，不应断言具体数字。
3. `builtin03_types_compatible` / `builtin08_choose_expr`：与上文第 1、2 节同根因，
   期望值按复合字面量降级的行为写死（限定符比较期望 0、数组/聚合比较会编译失败、
   choose_expr 分支类型统一），修复实现后这两个测试需要按 GCC 语义重写。

## 6. 新增测试清单（tests/c/p2/review/gnu/，16 个）

| 测试 | 覆盖 | 现状（c23cc） |
| --- | --- | --- |
| r01_tcp_qual | tcp 顶层限定符（GCC=1） | 失败（输出 0）— 缺陷 |
| r02_tcp_arrays | tcp 数组/不完整数组 | 编译失败 — 缺陷 |
| r03_tcp_aggregate | tcp 结构/联合/void/typedef | 编译失败 — 缺陷 |
| r04_tcp_funcptr | tcp 函数指针（标量路径） | 通过 — 回归保护 |
| r05_choose_type | choose_expr 分支类型独立 | 编译失败 — 缺陷 |
| r06_choose_ice | choose_expr 条件必须 ICE | compile-fail，c23cc 接受 — 缺陷 |
| r07_stmtexpr_ctrl | 语句表达式控制流 | 通过 |
| r08_stmtexpr_eval | 语句表达式求值 | 通过 |
| r09_typeof | typeof/typeof_unqual | 通过 |
| r10_alignof | alignof/alignof | 通过 |
| r11_asm_basic | 基本 asm、文件级 asm | 编译失败（FE stub） |
| r12_asm_extended | 修饰符/命名操作数/匹配位/`+r`/`%=` | 编译失败（FE stub） |
| r13_asm_mem | 内存操作数、memory clobber、XMM | 编译失败（FE stub） |
| r14_asm_regcount | 6 个活跃寄存器操作数 | 编译失败（FE stub；CG 池 5 个） |
| r15_asm_goto | asm goto 必须有命名诊断 | 编译失败（DIAG 待 FE） |
| r16_attr_place | attribute 位置/未知属性忽略 | 通过（PH2-GNU-ATTR 复审用） |

oracle 校验：`python3 scripts/validate_tests.py tests/c/p2/review/gnu` →
`{"total": 16, "counts": {"ok": 15, "unsupported": 1}}`（unsupported = r09 的
`__typeof_unqual__`，clang 15 不支持，gcc 13 支持）；lint 通过
（`{"tests": 16, "with_errors": 0}`）。

## 7. 修复优先级建议

1. PH2-ASM-FE 落地（解锁 11+5 个 asm 测试，r15 的 DIAG 一并）。
2. tcp/choose_expr 改为直接类型比较（第 1、2 节），同步重写 conf 的 2 个测试。
3. PH2-GNU-ATTR 验收后复审 attribute（r16 已备好）。

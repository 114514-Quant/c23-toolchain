# PH2-REV-FRONT 交叉审校报告：驱动、词法、预处理与解析的方言支持

审校对象：PH2-DRIVER（ELEC-502）、PH2-STD-LEX（ELEC-505）、PH2-STD-PP（ELEC-506）、
PH2-STD-PARSE（ELEC-507）四个已合入任务的方言支持实现。基准：C23（N3220）、C11（N1570）、
GCC 13 行为（本机无 gcc 二进制，GCC 行为依据 /tmp 下 GCC 13 源码 gcc13-c-parser.cc、
gcc13-c-lex.cc、directives.cc、expr13.cc 等核对；oracle 编译验证用捆绑 clang 15，
经 scripts/validate_tests.py）。

新增测试：`tests/c/p2/review/front/`（14 个：r01–r08 缺陷复现 + 对照/pin，p01–p06
已验证正确行为的回归 pin）。缺陷复现测试当前按预期失败（期望值 = GCC/glibc 行为）；
r05/r06 是一对行为 pin（见"缺陷 3"一节，经 gcc 13 核实为与 GCC 一致的行为，非缺陷）。
`validate_tests.py` 13 ok / 1 unsupported（r03 用到 C23 标签后声明，clang 15 尚不支持该
特性，属预期跳过）。

## 缺陷 1（PH2-STD-PARSE/Sema）：K&R 定义中 float 参数未按提升类型读取

- 症状：`double g(x) float x; { return x; }` 以 `g(1.5)` 调用返回 0.00（GCC 返回 1.50）。
  复现：`tests/c/p2/review/front/r01_knr_float_param.c`（run，期望 `1`）；对照
  `r02_knr_int_param.c`（int 参数正常，说明缺陷仅在 float→double 提升路径）。
- 标准/GCC 行为：C23 6.9.1p10（=C11 6.9.1p10）——标识符列表式（K&R）定义中，参数按
  默认实参提升（default argument promotions）调整类型：float 参数的传入槽位是 double，
  函数体内读取时按提升后的类型解释。GCC/clang 均如此实现。
- 疑似位置：`C23/Sema/Stmt.lean` 的 `checkFunctionDefKR`（约 297 行起）。函数类型一侧用
  `defaultArgPromoteTy` 生成参数类型（约 337 行 `let params := pdecls.map ...`），但局部
  变量却以**声明类型**创建（约 352 行 `let id ← newLocal { name := n, ty := t, ... }`），
  传入的 double 槽位被按 float 局部读取，未做转换。修复方向：局部类型与函数类型参数一致，
  统一取提升后的类型（或读取处插入 float→double 转换）。

## 缺陷 2（PH2-STD-PARSE）：case/default 后的声明在所有模式下硬解析错误

- 症状：`switch (1) { case 1: int x = 1; ... }` 报 `expected expression (at 'int')`，
  `-std=c2x` 下也失败；`default:` 同样。普通标签（`end: int y = 2;`）正常。
  复现：`tests/c/p2/review/front/r03_label_decl_c23.c`（compile，-std=c2x，当前失败）；
  `r04_label_decl_c11_strict.c`（compile-fail，-std=c11 -pedantic-errors，c23cc 当前正确拒绝，
  该 pin 通过）。
- 标准/GCC 行为：C23 6.8.1（N3220）允许标签出现在声明之前（labeled declaration），
  GCC 13 `-std=c23` 接受；C11 模式下 GCC 13 给 pedwarn（"a label can only be part of a
  statement; a declaration is not a statement"），`-pedantic-errors` 时升级为错误。
- 疑似位置：`C23/Parse/Stmt.lean` 的 `parseStatement`，case/default 分支（约 219–226 行）
  `return .case_ e (← h.statement) loc` / `.default_ (← h.statement) loc`——递归进
  `h.statement`，而声明不是 statement，故硬错误。`parseCompound`（约 235 行起）对普通标签
  的处理是正确的（标签记入 block-item 流，后续声明照常解析，preC23 pedwarn 在约 250–252
  行）；case/default 应走同样的 block-item 路径（或其子句体允许声明），否则那两行
  pedantic 代码对 case/default 是死代码。

## 缺陷 3（PH2-DRIVER）：`-w` 与 `-pedantic-errors` 的交互 —— 经 gcc 13 核实，不是缺陷

- 原判：`c23cc -std=c11 -w -pedantic-errors` 编译 `int x = {};` 无任何诊断、退出 0，
  曾据此认为 pedantic-errors 应不受 `-w` 影响、判为缺陷。
- **gcc 13 复核结论（Leader 实测 gcc 13.3，`-fsyntax-only` 与 `-c` 均退出 0）**：GCC 的
  `-w`（inhibit_warnings）同样抑制经 `-pedantic-errors` 提升的诊断，同参数下 GCC 13
  也接受 `int x = {};`。c23cc 当前行为与 GCC 一致，**不是缺陷**，已将原 compile-fail
  测试改为行为 pin：`tests/c/p2/review/front/r05_w_pedantic_suppressed_pin.c`
  （compile，`-std=c11 -w -pedantic-errors`，期望编译成功；clang 15 oracle 无法验证
  该行为，故 ORACLE: none，以 gcc 13 为准）；对照
  `r06_pedantic_errors_without_w.c`（不带 -w 时 `-pedantic-errors` 正确报错，该 pin
  通过）——两者构成一对方言行为 pin。
- 代码位置（仅记录，非缺陷）：`C23/Core/LangOpts.lean` 的 `WarnOpts.isEnabled`
  （166–167 行）`if w.suppressAll then false` 无视严重级别整体关闭诊断；与 GCC 的
  inhibit_warnings 语义一致，无需修改。

## 其他发现（PH2-DRIVER / PH2-STD-LEX）

- GNU 属性在嵌套声明符中的位置：`int (__attribute__((noreturn)) *fp)(void);` 失败
  （`expected declaration specifiers`），GCC/clang 全模式接受。复现
  `r07_attr_nested_declarator.c`（compile，当前失败）。疑似 `C23/Parse/Decl.lean` 的
  `parseDeclarator` 在进入括号嵌套声明符后未先消费属性；其余已测属性位置（声明符后、
  声明前、参数内、枚举成员、struct 体后、顶层 `*` 前）均正确。
- `-std=` 拼写与 `__STDC_VERSION__`/`__STRICT_ANSI__`：c11/c17/c2x/c23/gnu* 全部与 GCC
  一致（201112/201710/202311、strict 仅严格模式），p2/driver 既有 33 项已覆盖，未发现缺陷。
- `-O4`/更高优化级别被驱动拒绝，GCC 接受（-O4 等价 -O3 再加内联变化）。复现
  `r08_o4_flag.c`（compile，当前失败）。属选项解析过严，非语义错误。
- 词法（PH2-STD-LEX）：关键字方言（bool/true/false/static_assert/alignas/thread_local/
  nullptr/constexpr 在 c11 为标识符、c23 为关键字）、数字分隔符、UCN、utf8 字符字面量
  仅限 C23（c11 下 `u8'a'` 按标识符+char-const 词法化，与 GCC 13 一致）、typeof 在
  gnu11 静默 / c11 -pedantic-errors 报错——均与 GCC 一致，pin：p01、p02、p03、p04。

## 预处理（PH2-STD-PP）核对结论

`#error` 后继续并整体退出 1（多条 #error 全部报告）、`#warning` → `[-Wcpp]`、
c11 -pedantic 下 `#warning` 追加 "'#warning' before C23 is a GCC extension"（与 GCC 13
directives.cc 文案一致）、`#elifdef` 在活动组/被跳过组的行为、`__has_include`/
`__has_attribute`/`__has_builtin`/`__has_c_attribute` 在 `#if` 中可用且
`defined(__has_include)` 为真、查询宏出现在普通代码时报 undeclared identifier、
`__VA_OPT__` c23 可用 / c11 pedantic、`#embed` c11 静默（契约）/ -pedantic 报错——
均与 GCC 13 一致，未发现缺陷。pin：p05（__VA_OPT__）、p06（__has_include）。

## 已知限制（非本次缺陷，仅记录）

- struct/union 上的 `__attribute__((packed))`/`aligned` 尚不生效（PHASE2.md §9 已声明，
  待 Sema.Decl 后续任务），未列为缺陷。
- `PH2-STD-LEX`（ELEC-505）按 Leader 说明仍在返工中；本次审校基于当前 main（ca227dd）
  的词法行为，返工合入后建议对 p01–p04 与 r05/r06 重新跑一遍。

## 验证与提交说明

- 本机无 gcc；oracle 为捆绑 clang 15（validate_tests.py auto→clang）。GCC 行为结论均从
  /tmp 的 GCC 13 源码核对，最终以 Leader 的 gcc13 复核为准。
- r01/r02 用 `-std=gnu11` 固定，使 clang 15 oracle 可验证 K&R 定义（C23 模式下 clang 15
  已移除 K&R 定义支持）；缺陷本身与方言无关，c23cc 在 gnu11 下同样复现（返回 0）。
- r03（C23 标签后声明）在 clang 15 下 unsupported，属预期；GCC 13 -std=c2x 可验证。
- r05（-w 抑制 pedantic-errors 提升）同样超出 clang 15 的可验证范围（clang 在 c2x 下
  直接拒绝 `int x = {};`），ORACLE: none，以 Leader 实测的 gcc 13.3 行为为准。

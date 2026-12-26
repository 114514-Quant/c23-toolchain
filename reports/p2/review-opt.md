# PH2-REV-OPT — 交叉审校：优化流水线（ELEC-549）

审校对象：`-O1`/`-O2` 优化流水线（`C23/Opt/`），覆盖四个上游任务
**PH2-OPT-SSA**、**PH2-OPT-INLINE**、**PH2-OPT-LOOP-GVN**、**PH2-OPT-BENCH** 的产出。
方法：逐行静态审读 + 50 余个差分探针（-O0/-O1/-O2 三级对比）+ 随机差分测试
（difftest，种子 4242×60、777×80 含 clang 对照，全部一致）+ 12 个新增回归测试
（`tests/c/p2/review/opt/`，gcc/clang 双 oracle 校验通过）。

## 结论速览

| 任务 | 状态 | 审校结论 |
|---|---|---|
| PH2-OPT-INLINE | 已合并（89bc735） | 逐行审读未发现语义缺陷；12 项行为探针全部一致 |
| PH2-OPT-SSA | 未合并（`SSA.lean` 16 行恒等桩） | 审校顺延；已预置 3 项契约守护测试 |
| PH2-OPT-LOOP-GVN | 未合并（`Loop.lean`/`GVN.lean` 恒等桩） | 审校顺延；已预置循环+调用测试 |
| PH2-OPT-BENCH | 报告已产出 | 数据可信；triage 4 项中 3 项已在当前 main 修复，1 项与优化无关 |

## PH2-OPT-INLINE（已实现，重点审读）

`C23/Opt/Inline.lean`（365 行）逐行审读，重点核对：

- **被调排除**（`blocksInlining`）：含 `alloca`/`vaStart`/`vaArg`/`vaCopy`/`asm`/
  `frameAddr`/`retAddr` 的函数、变参函数、`noinline` 函数一律不内联；递归经
  `recursiveNames` 排除（自递归与互递归均安全，见 rev_opt_004）。
- **重命名**：vreg/slot/label 三个独立 fresh 基址（`vBase`/`sBase`/`lBase`），
  续块标号 `cont = lBase + maxLabelOf g + 1`，与调用方既有标号无碰撞
  （rev_opt_008 的 switch/goto/多标号被调方覆盖）。
- **slot 拼接**：`sBase = ws.slots.size`（拼接前），多次内联时第二个被调方的
  slot 基址基于已增长后的数组——多被调方、不同 slot 数、调用方自有 slot 的
  组合探针（p21/p23/p31/p48/p49）全部一致。
- **聚合参数**：标量按值 copy、聚合 memcpy 进新 slot，被调方内写聚合参数不外泄
  （rev_opt_005）。
- **预算**：静态 40 指令/8 块（内联后 16/4）、`alwaysInline` 不限、增长预算
  `growthBudget = 256`；预算只影响"内联与否"，不影响可观测结果（rev_opt_011
  用深链 + 大被调方 + 嵌套同被调方验证两种决策结果一致）。
- **siteCompatible**：实参个数/类型/变参性不匹配即保留调用——`.none`/`.scalar`
  不匹配使 `calleeBlock` 中 ret-none-from-scalar-callee 的 `.copy d .i32 (.imm 0)`
  分支不可达（仅记录，非缺陷）。

## 流水线与验证护栏

`C23/Opt/Pipeline.lean`：`-O1` = fold→CFG→SSA→fold；`-O2` =
inlineModule→fold→CFG→SSA→GVN→Loop→SSA→CFG→fold。每个改写 pass 都经
`guarded`/`guardedModule` 包裹：`IR.verifyFunc`/`verifyModule` 失败即回退原函数。
`C23/IR/Verify.lean` 的检查足够强（vreg 类型表、defined-before-use 数据流不动点、
slot 范围、符号存在性、ret/RetKind 一致性、vaStart 位置），因此该护栏可信——
即使未来 SSA/GVN/Loop 产生病态 IR，也会在验证处回退而不是误编译。

## 差分探针（全部 -O0/-O1/-O2 一致）

结构体参数/返回（memory 类 3×long、SSE 类 float×2/double×2/int×2、嵌套、
union、位域）、12 int + 10 double 栈参、静态局部跨两个内联点、全局函数指针
初始化保活、互递归、switch/直落被调方、循环内调用、双调用副作用计数、
volatile 读写跨调用、无符号回绕经内联+fold、除/模符号、char/bool/short/float
参数转换、memcpy/memzero、goto、短路/三目/逗号中的调用次数、10 调用链。
difftest：`--seed 4242 --count 60` 与 `--seed 777 --count 80 --with-clang`
全部一致。

## PH2-OPT-BENCH 报告核对

`reports/p2/bench.md`（1aa496f 生成）：14 个程序 × 5 配置 CHECK 一致——与
本次探针结论相符，数据可信。`reports/p2/ratchet*.md`/`opt-triage.md` 列出的
4 个 -O1/-O2 差异项在当前 main 复验：

- `lang/c23decl/constexpr-int`：48/48 三级全过（已修复）。
- `lang/w5_concepts/repr_limits`：38/38 三级全过（已修复）。
- `libc/printf/t0117_mixed_int`：三级全过（已修复）。
- `libc/freestanding/t63_stdalign_alignas`：-O0 即失败（exit 7）、-O1 反而通过
  ——是前端/头文件层缺陷被 -O1 的常量折叠掩盖，与优化器无关，不在本任务范围。

## 覆盖缺口（记录，不阻塞）

- `__atomic_*` 内建与 `<stdatomic.h>` 被前端拒绝（PH2-ATOMIC ELEC-542 未合并），
  asm 语句被 `C23/Sema/Asm.lean checkAsmStmt` 桩拒绝（PH2-ASM-FE ELEC-539 未合并）
  ——原子/asm 端到端优化测试今日无法编写；SSA/GVN 合并后需补
  "volatile 不跨调用缓存、asm 副作用不删"两类守护测试。
- `lang.opt.ssa`/`lang.opt.loop` 特性位已存在但对应 pass 为恒等桩，本目录的
  rev_opt_003/007/009 即为其落地后的回归守护。

## 新增测试（tests/c/p2/review/opt，12 个，全部三级一致 + clang oracle 校验）

rev_opt_001 静态局部跨内联点唯一性；rev_opt_002 调用恰好一次（短路/三目/逗号/
嵌套实参）；rev_opt_003 volatile 不缓存不消除；rev_opt_004 递归/互递归不内联；
rev_opt_005 结构体 ABI 经内联；rev_opt_006 函数指针保活 + 直接/间接双路径；
rev_opt_007 DCE 只删不可观测存储；rev_opt_008 CFG（switch 重定向/直落/goto/
循环混合）；rev_opt_009 循环携带状态经内联调用；rev_opt_010 常量折叠与运行时
语义一致（除模符号/移位/回绕/混合符号比较）；rev_opt_011 内联预算两决策同果；
rev_opt_012 变参（va_start/va_copy 函数不内联、printf 动态宽度）。

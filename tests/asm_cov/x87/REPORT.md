# W5-A-X87 — 汇编器指令覆盖报告：fld/fstp（x87 浮点装载/存储与栈运算）

- 测试目录：`tests/asm_cov/x87/`，共 4 个 `.s` 文件，GNU as 2.41（`as --64`）全部接受，合计 **175** 条指令（`objdump -d` 统计）。
- 对照方法：`as --64 -o g.o f.s && objdump -d g.o` 与 `./.lake/build/bin/c23cc -c f.s -o c.o && objdump -d c.o`，逐字节比较 `.text`。
- 覆盖范围：fld/fstp（m32/m64/m80 及 `%st(i)` 寄存器形式）、fild/fistp/fisttp（整数装载/存储）、fadd/fsub/fsubr/fmul/fdiv/fdivr（st 形式与 p 形式）、fxch、fchs、fabs、fldz/fld1、fucomip/fcomip、fnstcw/fldcw、fnstsw。

## 逐文件结果

| 文件 | 指令数 | GNU as | c23cc | `.text` 字节比较 |
|---|---|---|---|---|
| `x87_fld_fstp.s` | 44 | 全部接受 | 接受 | **完全一致**（120 B） |
| `x87_int_io.s` | 32 | 全部接受 | 接受 | **完全一致**（88 B） |
| `x87_arith.s` | 61 | 全部接受 | **拒绝**（第 15 行 `fadd %st(1), %st` 起整文件拒绝） | 无法整文件比较 |
| `x87_ctrl_cw.s` | 38 | 全部接受 | **拒绝**（第 19 行 `fnstsw (%rsp)` 起整文件拒绝） | 无法整文件比较 |

c23cc 接受的指令（含两个被拒文件中逐条探针验证通过的部分）编码与 GNU as **逐字节一致**：175 条中 130 条被 c23cc 接受且无一编错，45 条被拒绝（全部是解析层拒绝，见下表）。差距全部是"拒绝"而非"编错"。

## c23cc 拒绝的指令（按缺口分组）

| 指令组 | 数量 | GNU as 字节（代表例） | c23cc 表现 | 可能的原因（模块） |
|---|---|---|---|---|
| st 寄存器算术（目的为 st(0)，D8 C0+i）：`fadd %st(1), %st`、`fsub`、`fsubr`、`fmul`、`fdiv`、`fdivr` 各 st(1)/st(2) | 12 | `fadd %st(1), %st` → `d8 c1`；`fdivr %st(2), %st` → `d8 fa` | 解析层拒绝 `error: invalid assembly` | `C23/Parse.lean`：`parseX87` 只接受无操作数 p 形式与 `%st(i)` 单操作数形式，双操作数 `%st(i), %st` 形式未实现 |
| st 寄存器算术（目的为 st(i)，DC C0+i）：`fadd %st, %st(1)`、`fsub`、`fsubr`、`fmul`、`fdiv`、`fdivr` 各 st(1)/st(3) | 12 | `fadd %st, %st(1)` → `dc c1`；`fdiv %st, %st(3)` → `dc fb` | 同上 | 同上（`C23/Parse.lean` 的 `parseX87`） |
| 带显式操作数的 p 形式（DE C0+i）：`faddp %st, %st(1)`、`fsubp`、`fsubrp`、`fmulp`、`fdivp`、`fdivrp` 各 st(1)/st(2) | 12 | `faddp %st, %st(1)` → `de c1`；`fdivrp %st, %st(2)` → `de fa` | 同上（无操作数形式 `faddp` 等可接受且编码一致） | 同上；`parseX87` 的 `ops.isEmpty` 分支只覆盖无操作数形式 |
| `fxch` 无操作数（隐含 `%st(1)`） | 1 | `d9 c9` | 同上，`parseX87` 只实现了 `fxch %st(i)` | `C23/Parse.lean` |
| `fnstsw`（m16 与 `%ax` 形式） | 3 | `fnstsw (%rsp)` → `dd 3c 24`；`fnstsw %ax` → `df e0` | 解析层拒绝 | `C23/Parse.lean`：助记符表无 `fnstsw`（`fnstcw`/`fldcw` 已实现） |
| `fucomip` 无操作数（隐含 `%st(1)`） | 1 | `df e9` | 解析层拒绝；`fucomip %st(i), %st` 形式可接受 | `C23/Parse.lean`：无操作数形式未实现 |
| `fcomip %st(1), %st`（DF F0+i） | 4 | `fcomip` | 解析层拒绝；`fucomip` 已实现而 `fcomip` 缺失 | `C23/Parse.lean` |

## c23cc 已正确支持（与 GNU as 逐字节一致）的覆盖面

- fld/fstp 全部存储形式：`flds/fldl/fldt`（m32/m64/m80）、`fstps/fstpl/fstpt`，含 disp(%reg)、disp(%base,%index,scale)、负位移。
- fld/fstp 寄存器形式 `fld %st(i)`（D9 C0+i）、`fstp %st(i)`（DD D0+i），i=0..7 全覆盖。
- 整数装载/存储：`filds/fildl/fildll`（DF /0、DB /0、DF /5）、`fistps/fistpl/fistpq`（DF /3、DB /3、DF /7）、`fisttps/fisttpl/fisttpq`（DF /1、DB /1、DD /1）。
- 栈运算无操作数 p 形式：`faddp`（DE C1）、`fmulp`（DE C9）、`fsubp`（DE E9）、`fsubrp`（DE E1）、`fdivp`（DE F9）、`fdivrp`（DE F1）——c23cc 与 GNU as 对 fsubp/fsubrp、fdivp/fdivrp 的编码完全一致（AT&T 语义）。
- `fxch %st(i)`（D9 C8+i，i=1..7）、`fld1`（D9 E8）、`fldz`（D9 EE）、`fchs`（D9 E0）、`fabs`（D9 E1）。
- 控制字：`fnstcw`（D9 /7）、`fldcw`（D9 /5）m16 形式。
- `fucomip %st(i), %st`（DF E8+i）+ 条件跳转（CTRL 组，局部标签）。

## 备注

- `jbe 1f` 等数字局部标签引用：c23cc 支持（整文件汇编通过）；单条探针中 GNU as 报错是探针环境未定义标签所致，非差异。
- 本任务未修改汇编器源码；以上缺口供 Leader 生成修复任务（全部落在 `C23/Parse.lean` 的 x87 助记符表）。

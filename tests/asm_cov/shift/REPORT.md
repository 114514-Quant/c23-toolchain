# REPORT — W5-A-SHIFT 汇编器指令覆盖：shl/shr/sar/rol/ror 及相关指令

## 概述

- 测试文件：`shift.s`、`muldiv.s`、`bitops.s`、`double_shift.s`（4 个 `.s` 文件，均被 GNU as 2.41 接受）。
- 指令总数：**285**（`verify` 脚本按 `objdump -d` 计数；源码行 281 条，两条 64 位大立即数 `movq` 各被 objdump 解码为 2 条）。
- 对比方法：逐条指令单独成文件，`as --64` 与 `c23cc -c` 各自汇编，比较 `.text` 字节
  （`objdump -d` 反汇编确认）。逐文件整汇编对比结果：`c23cc_text_identical_files = 0`
  （每个文件都因至少一条 c23cc 拒绝的指令而整体失败，见下表）。

## 结果汇总

| 文件 | 指令数 | GNU as | c23cc 接受 | c23cc 拒绝 | 字节不一致 |
|---|---|---|---|---|---|
| shift.s | 113 | 全部接受 | 88 | 25 | 0 |
| muldiv.s | 56 | 全部接受 | 53 | 3 | 0 |
| double_shift.s | 32 | 全部接受 | 4 | 28 | 0 |
| bitops.s | 80 | 全部接受 | 6 | 74 | 0 |
| **合计（源码行）** | **281** | | **151** | **130** | **0** |

**c23cc 当前表现**：凡是它接受的指令，编码与 GNU as **逐字节一致**（0 条不一致）。
差距全部是"拒绝"而非"编错"：130 条被拒指令落在 8 个明确的缺口里。

## c23cc 拒绝的指令（按缺口分组）

| 指令组 | 数量 | GNU as 字节（代表例） | c23cc 表现 | 可能原因 |
|---|---|---|---|---|
| 单操作数移位/循环（隐含 1 位计数）：`shlb %al`、`shlq %rax`、`shrw %si`、`sarl %eax`、`rolb %al`、`rorq %rax`、`salq %rax` … | 25 | `shlq %rax` → `48 d1 e0`；`shlb %al` → `d0 e0` | `error: invalid assembly` | `Parse.lean`：`parseOne` 不分发移位/循环助记符，`shiftCntOf?` 只处理双操作数形式（`$imm`/`%cl`），单操作数（隐含 1）形式未实现 |
| 双精度移位 shld/shrd（全部形式：imm8、%cl、reg/mem） | 28 | `shldq $12,%rbx,%rax` → `48 0f a4 d8 0c`；`shrdq %cl,%rbx,%rax` → `48 0f a4 d8`（shrd 为 `0f ad`） | `error: invalid assembly` | `Parse.lean`：助记符表（`parseTwoRest`/`parseThree`）完全没有 shld/shrd |
| 位测试 bt/bts/btr/btc（imm、reg、mem 形式） | 36 | `btq $32,%rbx` → `48 0f ba e3 20`；`btq %r9,%rbx` → `4c 0f a3 cb`；`btsq $40,%rbx` → `48 0f ba eb 28`；`btrq %r9,%rbx` → `4c 0f b3 cb`；`btcq $3,%rax` → `48 0f ba f8 03` | `error: invalid assembly` | `Parse.lean`：无 bt/bts/btr/btc 助记符 |
| 位扫描 bsf/bsr | 12 | `bsfq %rax,%rcx` → `48 0f bc c8`；`bsrq %rbx,%r8` → `4c 0f bd c3` | `error: invalid assembly` | `Parse.lean`：无 bsf/bsr 助记符 |
| popcnt / lzcnt / tzcnt（POPCNT/LZCNT/BMI1） | 18 | `popcntq %rax,%rcx` → `f3 48 0f b8 c8`；`lzcntq` → `f3 48 0f bd c8`；`tzcntq` → `f3 48 0f bc` | `error: invalid assembly` | `Parse.lean`：无 popcnt/lzcnt/tzcnt 助记符（F3 前缀编码也未实现） |
| 字节序反转 bswap（32/64 位） | 8 | `bswapq %rax` → `48 0f c8`；`bswapl %eax` → `0f c8` | `error: invalid assembly` | `C23/Asm/Parse.lean`：无 bswap 助记符 |
| AT&T 符号扩展 cbtw/cwtl（=cbw/cwde） | 2 | `cbtw` → `66 98`；`cwtl` → `98` | `error: invalid assembly` | `Parse.lean`：`parseNoOperand` 只有 cltq/cqto/cdq/cltd/cqo/cqto，缺 cbtw/cwtl（及 cbw/cwde 拼写） |
| 双操作数 imul 带立即数：`imulq $2, %rax` | 1 | `48 6b c0 02`（= `imul $2,%rax,%rax`） | `error: encoder: expected register or memory operand` | `EncodeInt.lean`：`imul2` 编码器不接受立即数源操作数（GNU as 把该形式改写为 3 操作数编码） |

## 其他观察（探针验证，非本目录文件）

1. **十六进制立即数解析缺失**：`movq $0x10, %rax` 被 c23cc 拒绝（`invalid assembly`），
   十进制 `movq $16, %rax` 通过。汇编器整数字面量只支持十进制（含负数），不支持
   `0x` 十六进制（也未测八进制）。GNU as 均接受。属 `C23/Asm/Parse.lean` 的
   整数字面量解析（`asmInt?` 一族）。本目录的 `.s` 文件因此全部改用十进制立即数书写。
2. **64 位大立即数**：`movq $<imm64>, %reg`（十进制，含超过 2^63 的无符号值）能被
   c23cc 接受且与 GNU as 编码一致。
3. **imul 3 操作数 imm32**：`imulq $305419896, %rdx, %r10` 通过且与 GNU as 一致
   （`4c 69 d2 78 56 34 12`）。

## 对后续修复轮次的建议（供 Leader 参考）

按影响排序：(1) `Parse.lean` 补 shld/shrd、bt 系、bsf/bsr、popcnt/lzcnt/tzcnt、bswap
助记符（共 96 条，占被拒指令 74%）；(2) 十六进制立即数字面量；(3) 单操作数移位形式；
(4) `EncodeInt.lean` 的 `imul2` 立即数形式；(5) cbtw/cwtl。

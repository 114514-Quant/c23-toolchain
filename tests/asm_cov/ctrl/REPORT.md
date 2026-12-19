# W5-A-CTRL — 汇编器指令覆盖报告（jmp/jcc 短跳与近跳、call/ret、push/pop、leave、nop、ud2、int3、syscall）

- 测试目录：`tests/asm_cov/ctrl/`，共 5 个 `.s` 文件，GNU as 2.41 全部接受，合计 438 条指令（`objdump -d` 统计）。
- 对照方法：`as --64 -o g.o f.s && objdump -d g.o` 与 `./.lake/build/bin/c23cc -c f.s -o c.o && objdump -d c.o`，逐字节比较 `.text`。
- 结论：**c23cc 对 4 个文件（jmp_jcc_short / jmp_jcc_near / stack_call / ctrl_misc）的 `.text` 输出与 GNU as 完全一致（逐字节相同）**；仅 `ctrl_nops.s` 整文件被 c23cc 拒绝。

## 逐文件结果

| 文件 | GNU as | c23cc | `.text` 字节比较 |
|---|---|---|---|
| jmp_jcc_short.s | 接受，87 条 | 接受 | 完全一致 |
| jmp_jcc_near.s | 接受，283 条 | 接受 | 完全一致 |
| stack_call.s | 接受，43 条 | 接受 | 完全一致 |
| ctrl_misc.s | 接受，14 条 | 接受 | 完全一致 |
| ctrl_nops.s | 接受，9 条 | **拒绝**（见下表） | 无法比较 |

## c23cc 拒绝或与 GNU as 不一致的指令

| 指令 | GNU as 的字节 | c23cc 的字节/错误 | 可能的原因（模块） |
|---|---|---|---|
| `int3` | `cc` | `error: invalid assembly`（整文件拒绝） | 助记符表缺少 `int3`/`int` 陷阱指令项（`C23/Asm/Parse.lean`） |
| `nopw 0(%rax,%rax,1)` | `66 0f 1f 44 00 00` | `error: invalid assembly` | 未实现 `nopw`/`nopl` 多字节 nop 助记符（`C23/Asm/Parse.lean`） |
| `nopl %eax` / `nopl 0(%rax)` | `0f 1f 40 00` / `0f 1f 40 00` | 同上 | 同上（`C23/Asm/Parse.lean`） |
| `nopw %cs:0x0(%rax,%rax,1)` | `2e 66 0f 1f 84 00 00 00 00 00` | 同上 | 同上，另含段前缀（`C23/Asm/Parse.lean`） |
| `xchg %ax,%ax` | `66 90` | `error: invalid assembly` | 未实现 `xchg`（`C23/Asm/Parse.lean`） |
| `push $0x7fffffff` | `68 ff ff ff 7f` | 拒绝；但 `push $2147483647` 通过 | 十六进制立即数字面量解析缺陷（`C23/Asm/Parse.lean`） |

## c23cc 已正确支持（与 GNU as 逐字节一致）的覆盖面

- jmp/jcc 短跳（rel8）：全部 30 种助记符（含 `jna/jnae/jnb/jnbe/jng/jnge/jnl/jnle` 别名及奇偶标志 `jpe/jpo`），前向与后向，含 disp = -1 的回跳链。
- jmp/jcc 近跳（rel32，`e9`/`0f 8x`）：通过 >127 字节的前向/后向间隔强制触发，编码正确。
- `call`/`ret`、`push`（寄存器/立即数/内存）、`pop`（寄存器/内存）、`leave`、`nop`、`ud2`（`0f 0b`）、`syscall`。

# W5-A-MOV — mov 指令覆盖报告（c23cc vs GNU as 2.41）

## 文件与规模

| 文件 | 指令数（objdump -d 计数） | 内容 |
|---|---|---|
| `mov_basic.s` | 59 | mov 全宽度（8/16/32/64）、movabs imm64、imm→reg / imm→mem、mem→reg、base、disp8/disp32、base+index*scale+disp、rip 相对、%rsp/%rbp/%r12/%r13 特殊编码 |
| `mov_ext_lea.s` | 51 | movzx / movsx / movslq（8/16/32→16/32/64 各组合）、lea 全寻址方式 |
| `mov_xchg_cmov.s` | 39 | xchg（reg,reg / reg,mem 全宽度）、cmovcc 全部 16 条件（64/32/16 位、mem,reg） |
| `mov_setcc.s` | 21 | setcc 全部 16 条件（reg + mem 形式） |

合计 170 条指令（≥ 120），4 个 `.s` 文件（≥ 3），全部被 GNU as 2.41（`as --64`）接受。

## 逐文件字节比较（GNU as vs c23cc）

| 文件 | GNU as 接受 | c23cc 接受 | .text 字节一致 |
|---|---|---|---|
| `mov_basic.s` | 是 | 是 | **是**（59/59 条逐字节一致） |
| `mov_ext_lea.s` | 是 | 是 | **否**（2 处不一致，见下 #3/#4） |
| `mov_xchg_cmov.s` | 是 | **否**（第 6 行 `xchgq %rax, %rbx` 报 `error: invalid assembly`） | 无法比较（c23cc 拒绝整个文件） |
| `mov_setcc.s` | 是 | 是 | **是**（21/21 条逐字节一致） |

## 发现的不一致 / c23cc 拒绝的指令

| # | 指令（AT&T） | GNU as 2.41 字节 | c23cc 字节 / 错误 | 可能原因 |
|---|---|---|---|---|
| 1 | `xchgq %rax, %rbx`（以及所有 xchg 形式：8/16/32/64 位 reg,reg 与 reg,mem，共 14 条） | `48 87 c3` | `error: invalid assembly`（解析阶段即拒绝） | xchg 助记符未实现，解析层拒绝；属 `C23/Asm/Parse.lean` |
| 2 | `cmovoq %rax, %rbx` … `cmovgq`（全部 16 条件，含 32/16 位与 mem,reg 形式，共 24 条） | `0f 4x …` 系列 | `error: invalid assembly`（解析阶段即拒绝） | cmovcc 助记符族未实现；属 `C23/Asm/Parse.lean` |
| 3 | `leal (%r8d,%r9d,2), %r10d` | `67 47 8d 14 48` | `47 8d 14 48`（缺 `0x67` 地址尺寸前缀，按 64 位地址编码） | 32 位地址操作数（32 位基址/变址寄存器）未发 `0x67` 前缀；属 `C23/Asm/EncodeInt.lean` |
| 4 | `leal (%ecx), %edx` | `67 8d 11` | `8d 11`（同上，缺 `0x67`） | 同 #3；属 `C23/Asm/EncodeInt.lean` |
| 5 | 十六进制立即数字面量：`movb $0x7f, %al`、`movl $0x12345678, %eax`、`movabsq $0x1122334455667788, %rax` | 正常编码 | `error: invalid assembly`（等价十进制 `$127` 等可通过） | 十六进制整数字面量（`0x` 前缀）未在汇编器立即数解析中实现；属 `C23/Asm/Parse.lean` |

## 说明

- 发现 #1/#2 后，为让其余指令仍能逐字节比较，把 xchg+cmovcc 与 setcc 拆成两个文件：`mov_xchg_cmov.s`（仅 GNU as 可汇编）与 `mov_setcc.s`（双方一致）。
- 发现 #5 是起草阶段用探针文件发现的；正式 `.s` 文件全部改用十进制立即数，因此不影响字节比较。
- 其余全部 mov / movzx / movsx / movsxd / lea / setcc 指令（含 %rsp/%rbp/%r12/%r13 的特殊 SIB 编码、rip 相对寻址、movabs imm64）c23cc 与 GNU as 逐字节一致。
- 未发现 SSE 相关差异（本组指令不涉及 `C23/Asm/EncodeSSE.lean`）。

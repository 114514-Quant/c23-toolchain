# W5-A-ALU — ALU 指令覆盖报告（c23cc 汇编器 vs GNU as 2.41）

## 范围与方法

- 目录：`tests/asm_cov/alu/`，4 个 AT&T 语法 `.s` 文件，共 **308** 条指令（`verify_task.py` 按 `objdump -d` 行数计为 312，多出的 4 行是 8 字节长指令的字节换行，如 `notq 0x1000(%rsp)`）。
- 覆盖：`add/sub/adc/sbb/and/or/xor/cmp/test`（8/16/32/64 位，reg-reg、reg-imm8、reg-imm32、reg-mem、mem-reg、mem-imm，含 disp、base+index*scale 寻址）与 `inc/dec/neg/not`（8/16/32/64 位，reg 与 mem）。
- 文件：
  - `alu_rr.s` — 寄存器-寄存器（含 REX 扩展寄存器 r8–r15、sil/dil/bpl/spl）
  - `alu_ri.s` — 立即数形式（imm8 / imm32 / imm16 / 负立即数）
  - `alu_mem.s` — 内存操作数形式（reg-mem / mem-reg / mem-imm / disp / base+index）
  - `alu_unary.s` — `inc/dec/neg/not`
- 对照方法：每条指令单独成文件，分别用 `as --64` 与 `c23cc -c` 汇编，`objdump -d` 提取 `.text` 字节逐条比较。

## 总体结果

| 指标 | 数值 |
|---|---|
| 指令总数 | 308 |
| GNU as 接受 | 308 / 308 |
| c23cc 接受 | 277 / 308 |
| 字节完全一致（双方都接受时） | **277 / 277（100%）** |
| c23cc 拒绝 | 31 |
| c23cc 接受但字节不一致 | **0** |

**结论：c23cc 目前没有"编码错误"（无字节不一致），只有 31 条"支持缺口"（直接拒绝）。**

## c23cc 拒绝的指令（31 条）

### 缺口 1：ALU 立即数只支持 imm8（符号扩展），缺少 imm32/imm16 完整形式 — 29 条

c23cc 对所有 ALU 双操作数指令的立即数形式只实现了 imm8 符号扩展编码；立即数超出 imm8 范围（如 `$0x12345678`、`$0x1234`）时直接报 `invalid assembly`。GNU as 对 64 位用 `REX.W + 81 /op imm32`，32 位用短形式 `05/2d/15/...`（acc 寄存器）或 `81 /op`，16 位加 `66` 前缀。

| 指令（alu_ri.s） | GNU as 字节 | c23cc | 归属模块 |
|---|---|---|---|
| `addq $0x12345678, %rax` | `48 05 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `subq $0x12345678, %rax` | `48 2d 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `adcq $0x12345678, %rax` | `48 15 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `sbbq $0x12345678, %rax` | `48 1d 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `andq $0x12345678, %rax` | `48 25 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `orq  $0x12345678, %rax` | `48 0d 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `xorq $0x12345678, %rax` | `48 35 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `cmpq $0x12345678, %rax` | `48 3d 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `testq $0x12345678, %rax` | `48 a9 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `addl/subl/adcl/sbbl/andl/orl/xorl/cmpl/testl $0x12345678, %eax`（9 条） | `05/2d/15/1d/25/0d/35/3d/a9 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `addw/subw/adcw/sbbw/andw/orw/xorw/cmpw/testw $0x1234, %ax`（9 条） | `66 05/2d/... 34 12` | 拒绝 | `EncodeInt.lean` |
| `subq $0x12345678, %r9` | `49 81 e9 78 56 34 12` | 拒绝 | `EncodeInt.lean` |
| `xorl $0x12345678, %r11d` | `41 81 f3 78 56 34 12` | 拒绝 | `EncodeInt.lean` |

注：imm8 范围内的立即数（`$7`、`$-1`、`$-128`）在所有宽度、寄存器和内存形式下全部正确。`addq $0x12345678, %r8` 一类的 REX + imm8 也正确。缺失的是 imm32/imm16 完整编码路径（`81 /op` 与 acc 短形式）。

### 缺口 2：`test` 的 mem-reg 形式（源为内存）— 2 条

| 指令（alu_mem.s） | GNU as 字节 | c23cc | 归属模块 |
|---|---|---|---|
| `testq (%rsp), %rax` | `48 85 04 24` | 拒绝（`encoder: unsupported instruction form`） | `EncodeInt.lean` |
| `testl (%rsp), %eax` | `85 04 24` | 拒绝（`encoder: unsupported instruction form`） | `EncodeInt.lean` |

注：`test reg, mem`（如 `testq %rax, (%rsp)`，`48 85 04 24`）c23cc 是支持的且字节一致——test 可交换，编码器只实现了 (reg, mem) 方向，缺 (mem, reg) 方向。修复时可在 `EncodeInt.lean` 里把 mem-reg 归一化到 reg-mem。

## 未发现的问题

- 无任何"c23cc 接受但与 GNU as 字节不同"的情况（0 mismatch）。
- SSE 模块（`EncodeSSE.lean`）未涉及：本任务不含 SSE 指令。
- `Parse.lean` 未发现缺陷：所有被拒指令都能被 c23cc 的解析器正确解析成 IR（错误均发生在 encoder 阶段，报 `unsupported instruction form` 或 `invalid assembly`）。

## 修复建议（供 Leader 生成修复任务）

1. `EncodeInt.lean` 的 ALU 立即数路径：补 imm32（64 位下 REX.W + 81，32 位 acc 短形式 05/2d/…，16 位 66 前缀）编码分支。
2. `test` 的 (mem, reg) 方向：与 (reg, mem) 归一化即可，一行改动。

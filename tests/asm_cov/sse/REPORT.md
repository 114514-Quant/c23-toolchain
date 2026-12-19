# W5-A SSE 汇编器覆盖测试报告（W5-A-SSE）

以 GNU as 2.41 为参照，对 c23cc 汇编器做 SSE 指令覆盖测试：
每个 .s 文件分别用 GNU as 与 c23cc 汇编，逐字节对比 .text 段，
不一致处用 objdump -d 定位到具体指令。

## 一、总览

| 文件 | 指令数 | GNU as | c23cc | .text 对比 |
|---|---|---|---|---|
| sse_arith.s | 51 | OK | OK | identical |
| sse_cmp_cvt.s | 42 | OK | OK | 8 insn mismatch |
| sse_logic.s | 23 | OK | OK | identical |
| sse_mov.s | 45 | OK | OK | identical |
| sse_movups.s | 11 | OK | REJECT | c23cc 拒绝: error: invalid assembly (第 9 行起全部 movups) |

合计 172 条指令，全部通过 GNU as 2.41。

## 二、缺陷 1：c23cc 拒绝所有 movups 形式

sse_movups.s 的 11 条 movups（寄存器-寄存器、内存加载、内存存储、
低/高编号 xmm 寄存器）全部被 c23cc 拒绝（error: invalid assembly），
GNU as 全部接受；同文件中 movaps/movapd/movd/movq 均正常。

## 三、缺陷 2：cvtsi2s 系列的 F3/F2 前缀按操作数形状而非助记符选择

sse_cmp_cvt.s 中 cvtsi2ss/cvtsi2sd 的 12 种形式有 8 条被编错：
c23cc 按「源操作数是否为 32 位寄存器」选择 F3/F2 前缀
（32 位寄存器源 → F3，其余 → F2），与助记符无关，导致两条指令
互相混淆；其余字节完全相同。

| 文件 | 偏移 | GNU as 字节 | c23cc 字节 | GNU as 反汇编 | c23cc 反汇编 |
|---|---|---|---|---|---|
| sse_cmp_cvt.s | 0x59 | `f30f2a0c24` | `f20f2a0c24` | cvtsi2ssl (%rsp),%xmm1 | cvtsi2sdl (%rsp),%xmm1 |
| sse_cmp_cvt.s | 0x5e | `f30f2a75f8` | `f20f2a75f8` | cvtsi2ssl -0x8(%rbp),%xmm6 | cvtsi2sdl -0x8(%rbp),%xmm6 |
| sse_cmp_cvt.s | 0x63 | `f20f2ae8` | `f30f2ae8` | cvtsi2sd %eax,%xmm5 | cvtsi2ss %eax,%xmm5 |
| sse_cmp_cvt.s | 0x67 | `f2450f2ae3` | `f3450f2ae3` | cvtsi2sd %r11d,%xmm12 | cvtsi2ss %r11d,%xmm12 |
| sse_cmp_cvt.s | 0x71 | `f3480f2ad0` | `f2480f2ad0` | cvtsi2ss %rax,%xmm2 | cvtsi2sd %rax,%xmm2 |
| sse_cmp_cvt.s | 0x76 | `f34d0f2aec` | `f24d0f2aec` | cvtsi2ss %r12,%xmm13 | cvtsi2sd %r12,%xmm13 |
| sse_cmp_cvt.s | 0x7b | `f3480f2a1c24` | `f2480f2a1c24` | cvtsi2ssq (%rsp),%xmm3 | cvtsi2sdq (%rsp),%xmm3 |
| sse_cmp_cvt.s | 0x81 | `f34c0f2a45f0` | `f24c0f2a45f0` | cvtsi2ssq -0x10(%rbp),%xmm8 | cvtsi2sdq -0x10(%rbp),%xmm8 |


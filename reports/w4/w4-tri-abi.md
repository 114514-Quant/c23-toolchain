# W4-TRI-ABI 分诊报告：函数调用约定运行期错误（11 个测试）

环境：SNAP-5，混合模式 `python3 scripts/run_tests.py --libc host`（c23cc 编译测试程序 +
`build/hostroot` 里的 libc）。每个测试都用
`python3 scripts/run_tests.py --libc host --filter '^<id>$' -v` 复现，并用
`./.lake/build/bin/c23cc --sysroot=build/hostroot --emit-ir` 与 `-S` 对照 IR/汇编定位阶段。

结论：11 个测试收敛为 4 个独立根因（见末尾按文件汇总表）。

---

### asm/call02_printf

阶段：汇编器（.s 输入的 `.string` 指令解析）
复现：
```asm
# aux/call02.s 的核心行（GAS 语义：\n = 0x0A）
fmt_str: .string "asm says %ld\n"
```
期望：字符串含真实换行（0x0A）；实际：字面反斜杠+n（字节 0x5C 0x6E）。
用 c23cc 汇编 `call02.s` 后 `objdump -s` 可见段内字节
`61 73 6d ... 25 6c 64 5c 6e 00`，printf 逐字输出 `asm says 7\nasm says 7`。
原因：`.string`/`.asciz`/`.ascii` 的数据处理把每个字符直接
`c.toNat.toUInt8` 写入字节，完全不处理 C 风格转义（`\n` `\t` `\0` `\\` `\"`、
八进制、十六进制），`\n` 被当成 0x0A 之外的两个字节 0x5C、0x6E 原样进段。
附带发现：两参数形式 `.section .rodata`（call02.s 用的就是它）不在指令分支里、
被静默跳过，字符串数据因此落进 `.text`（对本测试结果无影响，属同一解析器的缺陷）。
文件：`C23/Asm/Parse.lean`（`.string` 指令分支）。

---

### lang/func_abi/call_conv_narrow

阶段：后端（寄存器分配，XMM 溢出恢复）
复现：
```c
#include <stdio.h>
static int f1(double d) { return (int)d; }
static unsigned f2(int i) { return (unsigned)i; }
static unsigned char f3(int i) { return (unsigned char)i; }
int main(void) { printf("%d\n", f1(-3.99)); return 0; }
```
期望：`-3`；实际（原测试上下文中）：`0`。
IR 正确（`%3 = fsub f64 %2, 0x400fe...`），汇编显示：
```
movsd -8(%rbp), %xmm15     ; 溢出加载操作数1
movsd -24(%rbp), %xmm15    ; 溢出加载操作数2 —— 覆盖操作数1！
subsd %xmm15, %xmm15       ; 3.99-3.99 = 0
```
原因：XMM 溢出恢复只用一个保留 scratch 寄存器（xmm15）。同一条 SSE 双目指令的
两个溢出操作数都被加载进 xmm15，第二次加载覆盖第一次，运算退化为 x-x。
GPR 路径有 `spG.length > scratchRegs.length` 的保护，XMM 路径没有对应保护。
文件：`C23/CG/RegAlloc.lean`（`rewriteInstr` 的 XMM 溢出恢复）。

---

### lang/func_abi/farg_long_double

阶段：后端（long double 常量物化）
复现：
```c
#include <stdio.h>
int main(void) { long double a = 2.5L, b = 4.0L; long double c = a * b;
                 printf("%d %d\n", (int)c, c == 10.0L); return 0; }
```
期望：`10 1`；实际：`0 0`。
IR 正确（`fmul f80`），汇编显示常量按 64 位尾数物化：
```
movabsq $11529215046068469760, %rax   ; 0xA000000000000000 = 2.5L 的 80 位尾数
```
原因：`f80Push` 把 f80 常量的位型 `b % 2^64`
（只剩 64 位尾数，**16 位指数字段被丢弃**）当作 f64 位型用 `fldl` 加载。
2.5L（80 位型 0x4000A000000000000000）被物化成 -2.0，4.0L 变 -0.0。
修复方向：f80≈f64 近似下应把 long double 常量降为 f64 位型
（与解释器 `floatOfBitsTy` 一致），或实现真正的 10 字节 `.tfloat` 物化。
文件：`C23/CG/ISelFloat.lean`（`f80Push`）。

---

### lang/func_abi/many_12int

阶段：后端（调用约定，被调方栈参数接收）—— 本根因的基准小节
复现：
```c
long f(int a1,int a2,int a3,int a4,int a5,int a6,int a7){ return a7; }
/* main: printf("%ld\n", f(1,2,3,4,5,6,7));  期望 7，实际 0 */
```
汇编证据（`-S`）：调用方正确 `pushq $7`；被调方却生成
`movl %ebx, -28(%rbp)` —— 第 7 个参数从 %ebx 取（从未被写入的 callee-saved
寄存器），而不是从入参栈区 `16(%rbp)` 加载。
原因：`C23/CG/ABI.lean` 的 `lowerParams` 对栈传参数只处理聚合体
（`copyBytes`）和 `.f80` 标量（x87 加载）；**整数/指针标量走栈
（第 7 个整型参起）的 `.scalar, .stack` 情形落入 `| _, _ => pure ()`，
参数 vreg 从未从入参栈区加载**，随后寄存器分配器把未定义 vreg 随手分给
某个 callee-saved 寄存器，读到垃圾。
本测试实测：wsum12(1..12) 期望 650/364，实际 91/182（= 前 6 项和，栈上 6 参全为 0）。
文件：`C23/CG/ABI.lean`（`lowerParams`）。

---

### lang/func_abi/many_16int

阶段：后端（调用约定，被调方栈参数接收）
复现：同 `many_12int` 基准小节（12 个 int 参数，第 7 个起走栈）。
实测：wsum16(1..16) 期望 1496，实际 91；第二组期望 816，实际 2632（栈上参数读到垃圾）。
原因：同 `many_12int` 基准小节（`lowerParams` 不加载栈传标量参数）。
文件：`C23/CG/ABI.lean`。

---

### lang/func_abi/many_7int

阶段：后端（调用约定，被调方栈参数接收）
复现：同 `many_7int` 基准小节（7 个 int 参数，第 7 个走栈）。
实测：sum7(1..7) 期望 7654321，实际 654321（第 7 参 g*1000000 项为 0）。
原因：同 `many_7int` 基准小节（`lowerParams` 不加载栈传标量）。
文件：`C23/CG/ABI.lean`。

---

### lang/func_abi/many_exit_code

阶段：后端（调用约定，被调方栈参数接收）
复现：sum9(1..9) 应返回 45，main 返回 45-38=7；实际栈上第 7-9 参为垃圾，
求和得 21，21-38 = -17，进程退出码 239（RUNTIME_ERROR signal/exit 239）。
原因：同 `many_12int` 基准小节（`lowerParams` 不加载栈传标量）。
文件：`C23/CG/ABI.lean`。

---

### lang/func_abi/many_mixed_widths

阶段：后端（被调方栈参数接收）
复现：mix8(char,short,int,long,unsigned,long long,unsigned char,short) 8 参，
第 7、8 参走栈。期望 204/-56，实际 189/1765。
原因：同 `many_12int` 基准小节（`lowerParams` 不加载栈传标量）。
文件：`C23/CG/ABI.lean`。

---

### lang/func_abi/many_ptr_args

阶段：后端（被调方栈参数接收，指针参数）
复现：8 个 `const int*` 参数求和，第 7、8 个指针走栈。
期望 360/360，实际 320/400（栈上指针读到垃圾地址附近的值）。
原因：同上（`lowerParams` 不加载栈传标量，指针也是标量）。
文件：`C23/CG/ABI.lean`。

---

### lang/func_abi/many_reuse_stack

阶段：后端（被调方栈参数接收）
复现：f10(1..10) 循环累加 2 次 + 差值修正，期望 105/115，实际 39/93
（= 只有前 6 参参与计算：2*21-3=39）。
原因：同 `many_12int` 基准小节（`lowerArgs` 不加载栈传标量）。
文件：`C23/CG/ABI.lean`。

---

### lang/func_abi/sarg_small_int

阶段：后端（寄存器传 3 字节结构体的第 3 字节提取）
复现：
```c
#include <stdio.h>
typedef struct { char c[3]; } S3;
static int use3(S3 s) { return s.c[0] + s.c[1]*10 + s.c[2]*100; }
/* main: S3 c = {{1,2,3}}; printf("%d\n", use3(c)); */
```
期望 `321`；实际 `121`（c[2] 读到 c[0] 的值 1）。
原因：3 字节聚合体按 1 个 eightbyte INTEGER 类在寄存器里传递（这部分符合
psABI），但被调方提取第 3 字节时发出 `.mov w8 (mem+2) (reg g)`，
而 w8 寄存器寻址在硬件上无法表达"寄存器第 2 字节"（字节寄存器只有 al..bh，
只覆盖每 32 位寄存器的低 2 字节），编码器只能发出低字节（%dil），
c[2] 被写成 c[0] 的值。需要先移位（`shrl $16` 后存 %dl）或改用 4 字节槽整体存储。
（同测试里 4 字节的 S2={short;char} 走 `movl` 整存路径所以正确。）
文件：`C23/CG/ABI.lean`（`storePieces` 的 n=3 尾块路径）。
---

## 按文件汇总

| 文件 | 根因 | 测试 |
|---|---|---|
| `C23/Asm/Parse.lean` | `.string`/`.asciz` 不处理转义序列；`.section .rodata` 两参数形式被跳过 | asm/call02_printf |
| `C23/CG/RegAlloc.lean` | XMM 溢出恢复只用 1 个 scratch（xmm15），双溢出操作数互相覆盖 | call_conv_narrow |
| `C23/CG/ABI.lean` | 被调方不加载栈传标量参数（第 7+ 个整型/指针参数） | farg_12int、farg_16int、farg_7int、farg_exit、farg_mixed、farg_ptr、farg_reuse |
| `C23/CG/ISelFloat.lean` | f80 常量按 64 位尾数物化，16 位指数字段丢失 | farg_long_double |
| `C23/CG/ABI.lean` | 3 字节寄存器传结构体的第 3 字节提取错误 | struct_arg_3byte |

修复优先级建议：1) 栈参数加载（影响 7 个测试，`lowerParams` 一处补全）；
2) 3 字节结构体；3) f80 常量物化；4) `.string` 转义。

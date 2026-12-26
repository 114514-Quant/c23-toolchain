# AF-LDBL：long double（x87 binary80）作为非 IEC 60559 扩展的定位论证，以及 `<fenv.h>` 对 x87 控制字/状态字的接入

- 任务：ELEC-500 AF-LDBL（ELEC-738），Annex F 方案 A（Nemo 12-22 决定）。
- 审计输入：`reports/annexf_audit.md`（ELEC-710，repo @ 3046d33）。
- 本报告只给结论与依据；`include/float.h` 的宏切换由 Leader 在最终 kit 中统一完成。

## 1. 结论

**`LDBL_IS_IEC_60559` 应取 0（不定义/定义为 0），即把本实现的 long double（x87 80 位扩展格式）定位为“非 IEC 60559 扩展”。** 按 Nemo 12-22 确认的方案 A，两项一致性宏 `__STDC_IEC_559__` 与 `__STDC_IEC_60559_BFP__` 不以 long double 为前提：float/double 的 Annex F 实现完成并经独立复核（RO-AF，ELEC-749）后，由 Leader 的启用 kit（FIX-P2-MAN115）定义；long double 作为非 IEC 60559 扩展格式（C23 F.2 允许），`LDBL_IS_IEC_60559` 为 0。

## 2. 条款依据

### 2.1 C23 5.2.4.2.2p8（`*_IS_IEC_60559` 宏的语义）

C23 5.2.4.2.2p8 规定：仅当浮点类型符合 IEC 60559 的 binaryN 交换格式或其扩展格式、且其运算满足 IEC 60559 的全部要求（舍入、异常、特殊值）时，`<float.h>` 才把该类型的 `*_IS_IEC_60559` 宏展开为 1；否则展开为 0。宏描述的是**整个类型运算的符合性**，不只是格式的参数（尾数位数、指数范围）。

### 2.2 C23 F.2（IEC 60559 绑定的前提）

Annex F.2 规定：float 为 IEC 60559 binary32、double 为 binary64 时，Annex F 的要求（F.3 运算符与特殊值、F.4 转换、F.5 附加库属性、F.6 优化、F.7 异常、F.8 舍入、F.9 私有信息、F.10 库函数）对 long double 仅在其符合 IEC 60559 扩展格式**并且**实现满足 F.3–F.10 的相应要求时才适用。审计报告（`reports/annexf_audit.md`）的结论是：F.2 的格式参数满足（64 位尾数、15 位指数），但 F.3/F.4/F.5/F.7/F.8/F.10 对 long double 存在多处不满足——尤其是 fenv 管理对 long double 完全未接入（F.5 不满足），sqrt/比较/fma 的舍入与标志行为不完整（F.3/F.8 部分缺口）。

### 2.3 x87 binary80 与 IEC 60559 的具体偏差

x87 80 位扩展格式本身满足 IEEE 754-2019 §3.7 对“扩展格式”的参数下限（精度 ≥ 64 位、指数范围 ≥ 15 位），但作为 C23 意义上的 IEC 60559 类型，以下行为不满足或无法保证：

1. **fenv 未接入（本任务修复前）**：`fesetround` 只写 MXCSR，x87 控制字的 RC 位不变，long double 运算恒为就近舍入；`fetestexcept` 只读 MXCSR，x87 状态字里的除零/无效/上溢/下溢/不精确标志全部不可见。这直接违反 C23 F.5（fenv 管理）与 F.7/F.8。
2. **非规范编码（pseudo-denormal、pseudo-NaN、unnormal）**：x87 的 80 位格式允许 IEC 60559 交换格式中不存在的非规范位模式；从内存加载时硬件会将其规范化，但位模式层面与 IEC 60559 的编码唯一性不一致。
3. **QNaN “indefinite” 的符号位**：x87 对 0/0 产生的默认 QNaN 符号位为 1（负零样式），与 IEC 60559 对 NaN 符号不作要求一致，但与 binary32/64 的实现惯例不同，属于实现定义行为。
4. **扩展精度中间结果的可见性**：long double 的运算在 x87 上以 80 位进行，`LDBL_EVAL_METHOD`（此处 `FLT_EVAL_METHOD == 0`）虽声明无过度精度，但 long double 自身的“扩展格式”地位依赖 x87 硬件，不可移植到无 x87 的目标。
5. **x87 特有的精度控制位（PC）**：IEC 60559 类型不允许实现随意改变有效精度；x87 控制字的 PC 位是一个 IEC 60559 之外的额外旋钮。

### 2.4 为什么取 0 而不是 1

- 取 1 的前提是“完全符合”，而 2.3 节的偏差（尤其 1、2）在当前实现下无法全部消除（非规范编码是格式固有的；sqrt/比较的舍入-标志行为属于编译器与库的后续任务）。
- 方案 A（Nemo 12-22 决定）要求：先补齐 Annex F、在实现与独立复核（ELEC-749 RO-AF）都有证据之后才定义 `__STDC_IEC_559__` / `__STDC_IEC_60559_BFP__`。在此之前，`LDBL_IS_IEC_60559` 取 0 是唯一诚实的取值。
- 取 0 不影响 float/double：`FLT_IS_IEC_60559 == DBL_IS_IEC_60559 == 1` 仍然成立（binary32/64 走 SSE，格式与行为均符合）。

## 3. 这一定位下 long double 的行为保证

### 3.1 仍然成立（本任务之后）

- **舍入方向**：`fesetround(FE_TONEAREST/FE_UPWARD/FE_DOWNWARD/FE_TOWARDZERO)` 同时设置 MXCSR 的 RC 位（bits 13–14）与 x87 控制字的 RC 位（bits 10–11），long double 运算跟随当前舍入方向；`fegetround` 从 MXCSR 读回（两半保持同步）。
- **异常标志**：long double 运算在 x87 状态字中置的标志（IE/ZE/OE/UE/PE，编码与 `<fenv.h>` 一致）通过 `fetestexcept`/`fetestexcept` 可见；`feclearexcept`/`feraiseexcept`/`fesetexcept`/`fegetexceptflag`/`fesetexceptflag` 对两半同时生效。
- **环境保存/恢复**：`fegetenv`/`fesetenv`/`feholdexcept`/`feupdateenv` 保存并恢复 x87 控制字与标志（x87 状态字不能选择性写入，清除时把幸存标志折入软件 overlay 后用 `fnclex` 整体清零，联合语义不变）。
- **默认环境**：`FE_DFL_ENV` 恢复 x87 默认控制字 0x037F（扩展精度 PC=11、就近舍入、全部异常屏蔽）并清空 x87 状态字与 MXCSR 标志。
- **模式**：`fegetmode`/`fesetmode`（含 `FE_DFL_MODE`）对两半同时恢复舍入方向，不动异常标志。

### 3.2 仍然不保证（定位为非 IEC 扩展的直接后果）

- 不定义 `__STDC_IEC_559__` / `__STDC_IEC_60559_BFP__`；程序不得假设 long double 满足 Annex F 的库函数要求（F.10）。
- 非规范位模式（pseudo-denormal 等）在位模式层面可能出现，`memcpy` 出来的 10 字节不保证是规范编码。
- NaN 的载荷（payload）与符号位是实现定义的；sNaN 的安静化结果位模式不保证（本实现：整数位置 1）。
- x87 状态字中的 stack fault（SF）/error summary（ES）位不映射到任何 `<fenv.h>` 标志。
- 库函数（`sqrtl`、`fmal` 等）对舍入方向与异常标志的响应仍以 `reports/annexf_audit.md` 记录的缺口为准，不在本任务范围内。

## 4. fenv 实现说明（`libc/src/fenv/fenv.c`）

- 硬件访问全部经由 `libc/arch/x86_64/fenv.s` 的既有 System V 小函数（`__c23_get_mxcsr`/`__c23_set_mxcsr`/`__c23_fnstsw`/`__c23_fnstcw`/`__c23_fldcw`/`__c23_fnclex`），该文件属 PIE-CORE，本任务未改动；C 文件中不使用内联汇编。
- `fesetround`：MXCSR bits 13–14 与 x87 控制字 bits 10–11 同步写入（编码相同：0 最近、1 向下、2 向上、3 截断）。
- `feclearexcept`：清软件 overlay、MXCSR 标志位；若 x87 状态字含被清标志，则先把幸存 x87 标志折入 overlay，再 `fnclex` 整体清零（x87 状态字不支持选择性写）。
- `feraiseexcept`/`fesetexcept`：置 overlay 与 MXCSR 标志位（x87 状态字不可写，overlay 代表之）；`feraiseexcept` 对 OE/UE 附加 PE（IEC 60559 要求）。
- `feupdateenv`：先取三源联合的当前标志，安装目标环境后再 OR 回去。
- `FE_DFL_ENV`：x87 控制字 ← 0x037F，MXCSR ← 0x1F80，两半标志清零。

## 5. 验证

- 新增端到端测试 `tests/c/p3/annexf_ldbl/`（7 个用例）：四种舍入方向的 tie/非 tie/负数用例（期望值来自精确有理数推导并与 gcc 13 + glibc 对照）、x87 异常标志逐个检查、±0/±∞/qNaN/sNaN、fegetenv/fesetenv/feholdexcept/feupdateenv/FE_DFL_ENV/FE_DFL_MODE 对 x87 的保存与恢复。
- 既有 `tests/c/libc/w5_fenv` 全部通过（默认与 `-O2`）。

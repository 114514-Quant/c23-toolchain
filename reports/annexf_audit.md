# Annex F (IEC 60559 浮点) 符合性审计 — c23cc

- 审计对象：`repo` @ `3046d33`（G1-LOCK wave-1），c23cc 编译器 + 自带 libc（`build/sysroot`）。
- 审计方式：只读源码审查 + 12 个探针程序（`reports/annexf/*.c`，输出 `*.out`），全部用
  `c23cc --sysroot build/sysroot` 编译并在本机 x86_64 运行。未修改任何代码或手册。
- 结论速览：**F.2 满足；F.3/F.4/F.6/F.7/F.8/F.9/F.10 部分满足；F.5（fenv 管理）对
  float/double 满足、对 long double 不满足**。`__STDC_IEC_559__` /
  `__STDC_IEC_60559_BFP__` **目前不可定义**（阻碍项见文末建议）。

---

## F.2 类型与 IEC 60559 参数（C23 6.2.5/5.2.4.2.2/Annex F.2）

**要求**：float/double 为 IEC 60559 binary32/binary64；`FLT_EVAL_METHOD`、
`FLT_ROUNDS`、`*_IS_IEC_60559` 宏正确；无过度精度（excess precision）。

**实测**（`reports/annexf/f2_types.c` / `f2_types.out`）：
- `FLT_EVAL_METHOD == 0`，`FLT_ROUNDS == 1`；`float_t == double`、`double_t == double`。
- `sizeof(float)==4, sizeof(double)==8, sizeof(long double)==16`（x87 80-bit 存储）。
- `LDBL_MANT_DIG == 64`，运行时验证 `1.0L + 0x1p-63L > 1.0L` 且 `+ 0x1p-64L == 1.0L`（真 64 位尾数）。
- `FLT_IS_IEC_60559 == DBL_IS_IEC_60559 == LDBL_IS_IEC_60559 == 1`。
- 无过度精度：`volatile float a/b` 与 `(double)a/(double)b` 位模式一致；float 运算在 SSE2 中按 binary32 舍入。
- -0.0 符号位、inf/NaN 位模式（0x7ff0000000000000 / 0x7ff8…）、DBL_TRUE_MIN=0x1p-1074 全部正确。
- 代码生成：f32/f64 走 SSE2（`addss/sd`、`ucomis`），f80 走 x87（`fldt/fstpt`），常量按完整 80 位模式编码（`C23/CG/ISelFloat.lean`）。

**结论：满足。**

## F.3 运算符与特殊值（Annex F.3/F.6/F.7）

**实测**（`reports/annexf/f3_ops.c`、`f3_fma_sqrt.c` / `*.out`）：
- 通过：inf/NaN/-0 全部算术组合的值正确；`inf-inf`、`inf*0`、`0/0` 产生 qNaN 并置
  FE_INVALID；`1/0` 置 FE_DIVBYZERO；上溢置 FE_OVERFLOW|FE_INEXACT；
  `DBL_MIN/3` 下溢置 FE_UNDERFLOW|FE_INEXACT；sNaN 正确安静化并置 FE_INVALID；
  NaN 比较全 false（`!=` 为 true）；`isunordered/isgreater/isless` 安静；
  signed-zero 规则（`(+0)+(-0)=+0`、`(-0)+(-0)=-0`、`(-0)*(-0)=+0`、`copysign`）全部正确；
  `fma(-0,-0,1)=1`、`fma(-0,1,+0)=+0`；`sqrt(+0/-0/inf/-1/NaN)` 特殊值与标志正确。
- **缺口**：
  1. `NaN < 1` 不置 FE_INVALID（编译为 `comisd` 非发信号比较）。FENV_ACCESS 默认 off 时
     这是允许的，但本实现没有 FENV_ACCESS pragma，用户无法选择发信号比较。
  2. `iseqsig(NaN,1)` 不置 FE_INVALID（C23 7.12.17 要求 unordered 时置 invalid）。
  3. `fma(inf,inf,-inf)` 返回 NaN 但不置 FE_INVALID（软件 fma 只在舍入路径置 INEXACT）。
  4. `fma` 上溢/下溢不置 FE_OVERFLOW/FE_UNDERFLOW（见 f3_fma_sqrt.out 两处 FAIL）。
  5. `sqrt` 用硬件 `sqrtsd`，恒为就近舍入，忽略动态舍入方向（IEEE 754 要求 sqrt 按
     当前模式舍入）。

**结论：部分满足**（值语义满足；异常标志与舍入方向对 fma/sqrt/比较不完整）。

## F.4 转换（Annex F.4）

**实测**（`reports/annexf/f4_conv.c` / `f4_conv.out`，34 项中 33 项通过）：
- `(int)`/`(long)` 截断正确；越界与 NaN 产生 indefinite 模式（INT_MIN/0x8000…）**并置
  FE_INVALID**（优于 x86 `cvttsd2si` 硬件默认——软件补了标志，符合 F.4 要求）。
- 不精确转换置 FE_INEXACT，精确转换不置标志。
- double→float：上溢→inf、亚正常舍入（0x1.8p-127→subnormal、2^-150 平局→0、2^-151→0）、
  2^24+1 平局→偶，全部正确；`(double)0.1f`、`(double)2^64-1`（uint64→double）正确。
- `fromfp/ufromfp/fromfpx` 家族（C23 7.12.14.4）：5 种舍入方向、宽度钳制、INEXACT 语义
  全部正确（`round` 参数为 `FP_INT_*` 常量）。
- `roundeven` 平局到偶正确。
- **缺口**：`(float)(2^64-1)`（uint64→float）结果错误（FAIL (float)2^64-1）——无符号
  64 位到 float 的转换代码生成有 bug。

**结论：部分满足**（唯一硬 bug：uint64→float）。

## F.5 fenv 管理（Annex F.8.2/F.8.4，C23 7.6）

**实测**（`reports/annexf/f8_fenv.out`，41 项全部通过）：
- 启动状态：标志全清、舍入=FE_TONEAREST（F.8.4 满足）。
- `fesetround` 四种模式对 float/double（SSE2）运算、float 转换、`rint/nearbyint/lrint`、
  `strtod` 全部生效；`fegetround` 与之一致。
- `fegetenv/fesetenv/feholdexcept/feupdateenv/fegetmode/fesetmode/FE_DFL_ENV` 往返、
  标志保持/清除/合并语义全部正确；`fesetmode` 不动标志、`feholdexcept` 清标志。
- `feraiseexcept` 置全部请求标志；`feraiseexcept(FE_OVERFLOW)` 同时置 INEXACT 且
  overflow 先于 inexact（F.8.7p2 满足）；UNDERFLOW 同理。
- 标志粘滞（sticky）直到 `feclearexcept`。
- **限制**：fenv 只管理 MXCSR + 软件覆盖（`libc/src/fenv/fenv.c`），x87 控制字/状态字
  从不读写 → long double（x87）运算不受 `fesetround` 影响、x87 异常对 `fetestexcept`
  不可见（见 F.6 节）。`FE_ALL_EXCEPT=0x3D`（无 FE_DENORMAL，允许）。

**结论：对 float/double 满足；对 long double 不满足（归入 F.6 缺口）。**

## F.6 long double（x87 binary80）

**实测**（`reports/annexf/f6_ldbl.c` / `f6_ldbl.out`）：
- `1.0L/3.0L = 0xa.aaaaaaaaaaaaaaabp-5`（64 位尾数，正确舍入）；`sqrtl(2)`、`fmal` 正确。
- `(double)/(float)` 收窄转换正确；`strtold` 正确舍入；`printf %Lf/%Lg` 正确。
- **缺口 1**：`fesetround` 对 long double 运算无效（三种模式下 `1.0L/3.0L` 结果相同）——
  x87 控制字未接入 fenv。
- **缺口 2**：x87 异常标志对 `fetestexcept` 不可见（`1L/0L` 后 divzero=0）。
- **缺口 3**：`printf %La` 对 long double 只打印 15 个十六进制位（真值 16 位，
  `0xa.aaaaaaaaaaaaaaabp-5` 打成 `0xa.aaaaaaaaaaaaaabp-5`），往返不相等——%La 精度损失。

**结论：部分满足**（数值本身正确；模式/标志/%La 三处缺口）。

## F.7 翻译期常量（Annex F.8.3/F.8.5/F.9.5）

**实测**（`reports/annexf/f9_opt.c`、`../probe/f9_static.c`）：
- `static double s = 1.0/3.0;` 在翻译期按 round-half-even 精确折叠，与运行时结果位一致
  （`C23/SSA/Init.lean` 用有理数精确计算）。
- **缺口**：`static double s = 0.0/0.0;`、`1.0/0.0`、`(float)1.1e75` 编译报错
  "initializer element is not a compile-time constant"——异常常量表达式不能折叠
  （GCC 均可折叠为 NaN/inf/inf）。F.8.5p2 要求静态初始化在翻译期完成求值。
- 翻译期浮点异常无诊断（recommended practice，未实现）。

**结论：部分满足。**

## F.8 优化（Annex F.9）

**实测**（`reports/annexf/f9_opt.c`，-O0 与 -O2 各跑一遍）：
- -O0 全部通过：`inf*0.0`→NaN、`0/0`→NaN、`(-0)+0=+0`、`(-0)*0=-0`、
  `(1+2^-53)-1==0`（平局到偶，未折叠）、`x/x` 未折叠、NaN 关系比较走 else 分支、
  循环体内 `1/0` 的标志在循环后可见。
- **-O2 缺口**：循环体内置 FE_DIVBYZERO 的除法被删除，标志丢失。FENV_ACCESS 默认 off
  时这是允许的（F.9.2p1），但本实现没有 FENV_ACCESS pragma，用户无法声明 on，
  因此**在优化下无法可靠测试浮点标志**。
- 静态初始化折叠与运行时一致（无 -O2 差异）；无 GVN/折叠对浮点的非法变换
  （`C23/Opt/GVN.lean` 明确排除浮点，`C23/Opt/Fold.lean` 只折叠整数）。

**结论：部分满足**（缺 FENV_ACCESS pragma 是根因）。

## F.7/F.8 pragma 与 FLT_ROUNDS（C23 7.6.2/7.6.3）

**实测**（`reports/annexf/f7_pragma.out`）：
- `#pragma STDC FENV_ACCESS ON`、`#pragma STDC FP_CONTRACT ON` 被静默接受（无警告、
  无效果）。C23 要求未知 STDC pragma 至少给出诊断；FENV_ACCESS on 应改变优化行为。
- `FLT_EVAL_METHOD==0` 正确；**`FLT_ROUNDS` 是静态 1**，`fesetround(FE_UPWARD)` 后仍为 1
  （C23 7.6.3 要求反映当前舍入模式）。

**结论：部分满足。**

## F.9/F.10 \<math.h>（Annex F.10）

**实测**（`reports/annexf/f10_math.c` / `f10_math.out`，60 项中 57 项通过）：
- `math_errhandling == (MATH_ERRNO|MATH_ERREXCEPT) == 3`（F.10p5 满足）。
- 域错误（`sqrt(-1)`、`log(-1)`、`acos(2)`、`pow(-1,0.5)`）：NaN + FE_INVALID + errno=EDOM ✓。
- 极点（`log(0)`、`pow(0,-1)`、`lgamma(0)`）：±inf + FE_DIVBYZERO + errno=ERANGE ✓。
- 上溢（`exp(1000)`）：inf + FE_OVERFLOW|FE_INEXACT + ERANGE ✓；
  下溢（`exp(-1000)`）：0 + FE_UNDERFLOW|FE_INEXACT + ERANGE ✓。
- 特殊值：`atan2` 四象限符号、`cos/sin/tan(±0/inf)`、`acosh(1)=+0`、`asin(-0)=-0`、
  `tanh(-0)=-0`、`exp(±0)=1`、`log(±0)=-inf`、`pow(inf,inf)`、`pow(1,NaN)=1`（C23）、
  `fmod/remainder/fmax/fdim/fmaximum_num/copysign(NaN)/ilogb(0/inf)/scalbn/frexp` ✓。
- **缺口**：
  1. `log10(0)` 返回 -inf + DIVBYZERO 但 **errno 未置 ERANGE**（`log(0)` 置了——不一致）。
  2. `fmin(+0,-0)` 返回 +0，应为 -0（C23 7.12.12.2：两零取 -0）。
  3. `modf(-0.5)` 的小数部分返回 +0，应保留符号 -0。
  4. `rint(2.5)` 不置 FE_INEXACT（C23 7.12.14.6 要求结果与参数不同时置 inexact）。

**结论：数学库错误处理与特殊值基本满足，4 处小缺口。**

## 十进制转换（F.5 相关，C23 7.12.3.4/9.x）

**实测**（`reports/annexf/f5_dec.c` / `f5_dec.out`，全部通过）：
- `printf %a` 精确（0.1、1e23、最小亚正常、DBL_MAX）；`%.17g`、`%.0f/%.0e` 平局到偶
  （0.5→"0"、1.5→"2"、2.5→"2"、3.5→"4"、-0.5→"-0"、9.5e2→"1e+03"）与 glibc 一致。
- `strtod` 正确舍入（0.1、1e23、5e-324、1e-300、2^1023、DBL_MAX、DBL_MIN 邻域难例
  2.2250738585072011e-308、1e-40、π 34 位、hex 亚正常），**并遵循当前舍入方向**；
  `-1e9999→-inf`；`scanf %lf` 正确舍入；`strfromd` 正确。

## 结论汇总表

| 节 | 主题 | 结论 |
|---|---|---|
| F.2 | 类型/参数/无过度精度 | 满足 |
| F.3 | 运算符/特殊值/标志 | 部分满足（iseqsig、fma 标志、sqrt/fma 舍入方向） |
| F.4 | 整数↔浮点转换 | 部分满足（uint64→float bug；其余含 fromfp 全对） |
| F.5 | fenv 管理（float/double） | 满足 |
| F.6 | long double | 部分满足（x87 模式/标志未接入、%La 损失精度） |
| F.7 | 翻译期常量 | 部分满足（异常常量不能折叠） |
| F.8 | 优化 | 部分满足（无 FENV_ACCESS，-O2 丢标志） |
| F.9 | FLT_ROUNDS/pragma | 部分满足（静态 FLT_ROUNDS、pragma 静默） |
| F.10 | math.h 错误处理 | 部分满足（4 处小缺口） |
| — | 十进制转换 | 满足 |

## 建议：能否定义 `__STDC_IEC_559__` / `__STDC_IEC_60559_BFP__`？

**结论：现在不能定义。** C23 17.2 要求定义即承诺 Annex F 全部行为；当前缺口会直接
违反承诺（尤其 long double 舍入方向、FLT_ROUNDS、fma/sqrt 方向）。建议先修以下阻碍项
（按性价比排序，估工为单人日）：

1. **uint64→float 转换 bug**（F.4）——代码生成错误，影响正确性。~0.5 天。
2. **FLT_ROUNDS 动态化**（F.9）——`FLT_ROUNDS` 改为可调用 `__c23_flt_rounds()` 读
   MXCSR/软件模式。~0.5 天。
3. **fma 异常标志**（F.3）——软件 fma 在 inf*inf、上溢、下溢路径补
   INVALID/OVERFLOW|INEXACT/UNDERFLOW|INEXACT。~0.5 天。
4. **iseqsig / 关系比较 invalid**（F.3）——iseqsig 用 ucomisd 路径置 invalid；
   `<` 等在 FENV_ACCESS on 时用发信号比较（当前无 pragma，可先修 iseqsig）。~0.5 天。
5. **log10(0) errno、fmin(+0,-0)、modf 符号、rint 类 INEXACT**（F.10/F.9）——各为
   libc 小修。~0.5 天。
6. **sqrt/fma 舍入方向**（F.3）——sqrt 走 x87 `fsqrt`（受 CW 控制）或按模式软件实现；
   fma 按模式舍入。~1 天。
7. **long double 接入 fenv**（F.5/F.6）——crt1 初始化 x87 CW=extended+就近、fenv.c
   同时读写 x87 CW/SW（或明确把 `LDBL_IS_IEC_60559` 置 0 并文档化 x87 为扩展）。
   ~2–3 天（推荐后者：binary80 作为非 IEC 扩展，float/double 完全 IEC）。
8. **翻译期异常常量折叠**（F.7）——静态初始化器支持 NaN/inf/上溢常量。~1 天。
9. **FENV_ACCESS/FP_CONTRACT pragma**（F.8）——至少对未知 STDC pragma 给诊断；
   完整 FENV_ACCESS on 语义工作量大（数周），可文档化为"仅 off"。

完成 1–8（约 6–8 人日）后，若采用第 7 项的"binary80 为扩展"路线，即可定义
`__STDC_IEC_559__`（=1）与 `__STDC_IEC_60559_BFP__`（=1）；`__STDC_IEC_60559_DFP__`
已预定义（202311L）。在此之前保持不定义是诚实且符合 C23 的做法（17.2 允许不定义）。

## 证据索引

- 探针源码与输出：`reports/annexf/f2_types.c|.out`、`f3_ops.c|.out`、`f3_fma_sqrt.c|.out`、
  `f4_fromfp`（并入 f4_conv）、`f4_conv.c|.out`、`f5_dec.c|.out`、`f6_ldbl.c|.out`、
  `f7_pragma.c|.out`、`f8_fenv.c|.out`、`f8_rint`（并入 f8_fenv）、`f9_opt.c|.out`、
  `f9_opt_O2.out`、`f10_math.c|.out`。
- 关键源码位置：`C23/PP/Types.lean`（预定义宏）、`include/float.h`、
  `C23/CG/ISelFloat.lean`（SSE2/x87 代码生成）、`C23/SSA/Init.lean`（翻译期折叠）、
  `C23/Opt/GVN.lean`（浮点不参与 GVN）、`libc/src/fenv/fenv.c`（MXCSR+软件覆盖）、
  `libc/src/math/exact/{sqrt,fma,rounding,fromfp}.c`、`libc/src/conv/strtod.c`、
  `libc/src/printf/core.c`。

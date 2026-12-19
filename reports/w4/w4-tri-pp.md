# W4-TRI-PP — 分诊报告：预处理运行期/输出错误（8 个测试）

SNAP-5 集成（c23cc 编译测试、链接 `build/hostroot` 里 clang 编译的 libc，`python3 scripts/run_tests.py --libc host`）中，下列 8 个测试失败。本报告只做根因分析，不改编译器代码。

复现方式：`python3 scripts/run_tests.py --libc host --filter '^<id>$' -v`；预处理类测试另用 `./.lake/build/bin/c23cc --sysroot=build/hostroot -E t.c` 对照 `-E` 输出。

---

### pp/macro/func_space_before_paren

- 阶段：预处理（宏调用识别）
- 文件：`PP/Directive.lean`（`processFile`/`runLines` 把 token 按物理行切分后逐行调用 `PP/Macro.lean` 的 `expandTokens`；`expandLoop` 的函数式宏分支只检查"本行内紧随的下一个 token 是否为 `(`"）
- 期望：`int b = 2;`；实际：`int b = F` 换行 `(2) ;`（宏未展开）
- 复现：
```c
#define F(x) x
int a = F (1);   /* 同行带空格：正常展开为 1 */
int b = F
(2);             /* 跨行：未展开 */
```
- 原因：C23 §6.10.4.1 规定调用点是"宏名后下一个预处理 token 为 `(`"，换行只是普通空白。实现按**物理行**逐行展开（`splitLines` → 每行一次 `expandTokens`），`F` 在行尾时 `rest` 为空，`expandLoop` 把名字原样输出；下一行的 `(2)` 永远看不到。需要把跨行的 `name (` 拼接（前瞻合并后续行）后再展开。

### pp/macro/paste_object

- 阶段：预处理（`##` 粘结，对象式宏）
- 文件：`PP/Macro.lean`（`expandLoop` 的对象式宏分支直接 splice `m.body`，没有走 `substBody`）
- 现象：`int x = PASTE;` 展开为 `int x = ab ## cd;`，期望 `int x = abcd;`
- 复现：
```c
#define PASTE ab ## cd
int x = PASTE;
```
- 原因：`##` 粘结只在函数式宏的 `substBody` 里做；对象式宏展开路径（`expandLoop` 的 `| none =>` 分支）把替换列表原样拼接，替换列表里的 `##` 既不粘结也不报错。C23 §6.10.4.3：替换列表中的 `##` 对两种宏都要执行粘结。

### pp/macro/std_ex_hash_hash

- 同 pp/macro/paste_object（同一根因：对象式宏替换列表中的 `##` 未执行粘结，`PP/Macro.lean` 的对象式宏展开分支缺少 `substBody`/粘结步骤）。

### pp/macro/std_ex_redefine_bad_func

- 阶段：预处理（`#define` 重定义约束检查）
- 文件：`PP/Directive.lean`（`#define` 分支）
- 现象：`compiled successfully but a diagnostic was required`（编译成功退出 0）
- 复现：
```c
#define FUNC(a) ( a )
#define FUNC(b) ( b )   /* 约束违反：必须诊断 */
```
- 原因：C23 §6.10.4.5（EXAMPLE 6 的无效部分）：重定义只有当"宏形式相同、参数名拼写相同、替换列表 token 逐一相同且 token 间空白相同"时才允许；否则是约束违反，必须出诊断。实现里对任何不同的重定义只往 stderr 打一行 `warning: 'X' macro redefined`（`IO.eprintln`），进程仍退出 0，既不区分"合法的相同重定义"与"非法重定义"，也不让编译失败。应实现 §6.10.4.5 的同一性比较，非法时按错误诊断退出。

### pp/macro/std_ex_redefine_bad_obj

- 同 pp/macro/std_ex_redefine_bad_func：同一根因（重定义同一性检查缺失，非法重定义只产生 stderr 警告、退出 0）。此处替换列表 token 不同（`(0)` vs `(1-1)`）。文件：`PP/Directive.lean`（`#define` 分支）。

### pp/macro/std_ex_redefine_bad_ws

- 同 pp/macro/std_ex_redefine_bad_obj：同一性检查还要求 **token 之间的空白相同**（`(1-1)` 与 `(1 -1)` 的 `-` 前空白不同 → 不相同 → 必须诊断）。当前仅 stderr 警告且退出 0，测试因此判 FAIL。文件：`PP/Directive.lean`（`#define` 分支）。

### pp/macro/std_ex_va_opt_h2h5

- 阶段：预处理（`__VA_OPT__` 占位符语义）
- 文件：`PP/Macro.lean`（`substBody`：`#` 字符串化分支与 `##` 粘结分支）
- 现象：5 行期望输出中第 3、4 行错：
  - H3：`H3(, 0)` → `#__VA_OPT__(X##X X##X)`，X 为空。期望 `""`（占位符在字符串化前被移除），实际输出 `#`。原因：`substBody` 的 `#` 分支只处理"`#` 后紧跟参数名"；`#__VA_OPT__(...)` 里 `__VA_OPT__` 查不到参数就走了 `| none =>` 分支把 `#` 当普通 token 输出，随后 `__VA_OPT__` 展开为空。C23 §6.10.4.1：`# __VA_OPT__(...)` 要把 `__VA_OPT__` 的（移除占位符后的）展开结果字符串化。
  - H4：`H4(, 1)` → `__VA_OPT__(a X ## X) ## b`，X 为空。期望 `a b`（占位符吸收 `## b`），实际输出 `ab`。原因：实现没有**占位符（placemarkers）**概念：`X ## X`（X 为空）应产生一个占位符，作为 `__VA_OPT__` 结果的最后一个 token 与后面的 `## b` 粘结，占位符吸收 `b`，留下 `a b`。当前实现对空粘贴操作数直接 `continue` 丢弃，于是外层 `##` 把 `a` 和 `b` 粘成 `ab`。需要引入占位符 token 并按 C23 §6.10.4.1 的占位符规则处理空粘贴操作数。
  - H5 行（`H5C(H5A())` → `ab`）当前碰巧正确。
- 复现：
```c
#define H3(X, ...) #__VA_OPT__(X##X X##X)
H3(, 0)        /* 期望 ""，实际 # */

#define H4(X, ...) __VA_OPT__(a X ## X) ## b
H4(, 1)        /* 期望 a b，实际 ab */
```

### pp/misc/predef_file

- 阶段：后端（IR 下降，指针减法）——**不是**预处理问题
- 文件：`IR/LowerExpr.lean`（`lowerPtrAdd`，约 314 行）
- 现象：`RUNTIME_ERROR signal/exit -11`（SIGSEGV）。`-E` 输出完全正确（`__FILE__` 展开为 `"tests/…/predef_file.c"`），预处理无问题；崩溃在运行期。
- 最小复现：
```c
#include <string.h>
int main(void) {
  const char *f = "abcdef";
  size_t n = strlen(f);
  const char *p = f + n - 2;   /* 崩溃点 */
  return p != 0;
}
```
- 期望 IR：`%off = n*1; %t = sub %ptr, %off`（指针减整数：`ptr - off`）。
- 实际 IR（`--emit-ir`）：
```
%5 = add i64 %4, %2      ; f + n
%6 = sext i32 2 to i64
%7 = mul i64 %6, 1
%8 = sub i64 %7, %5      ; ← 2 - (f+n)，操作数反了
```
- 根因：`lowerPtrAdd` 对 `p - i` 生成 `sub i64 <offset>, <pointer>`——减法没有交换律，操作数顺序错了（`p + i` 分支因加法可交换而侥幸正确）。结果指针值变成 `2-(f+n)` 的垃圾值，解引用即 SIGSEGV。修复：`negate` 时应生成 `sub i64 pa, off`（或对 off 取负后再 add）。

---

## 汇总（按文件）

| 文件 | 测试 | 修复方向 |
|---|---|---|
| `C23/PP/Directive.lean`（逐行展开驱动） | pp/macro/func_space_before_paren | 跨行宏调用：把 `name` 与后续行的 `(` 拼接后再展开 |
| `C23/PP/Macro.lean`（对象式宏展开） | pp/macro/paste_object、pp/macro/std_ex_hash_hash | 对象式宏替换列表也要执行 `##` 粘结 |
| `C23/PP/Directive.lean`（`#define` 分支） | pp/macro/std_ex_redefine_bad_func / pp/macro/std_ex_redefine_bad_obj / pp/macro/std_ex_redefine_bad_ws | 区分合法/非法重定义；非法重定义出**错误**诊断（当前仅 stderr 警告、退出 0） |
| `C23/PP/Macro.lean`（`substBody`） | pp/macro/std_ex_va_opt_h2h5 | `# __VA_OPT__` 字符串化；引入占位符 token，空粘贴操作数不丢弃 |
| `C23/IR/LowerExpr.lean`（`lowerPtrAdd`） | pp/misc/predef_file | `p - i` 的 IR 操作数顺序反了：应为 `sub ptr, off` |

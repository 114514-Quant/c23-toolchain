# ZH-REV-PPEXT 审查记录 —— 中文手册交叉审查：pp / pp-macros / extensions / ext-attributes / ext-asm / asm / asm-insns / c23ar

非译者交叉审查：把 `doc/zh_CN/` 下 `pp.texi`、`pp-macros.texi`、`extensions.texi`、
`ext-attributes.texi`、`ext-asm.texi`、`asm.texi`、`asm-insns.texi`、`c23ar.texi`
八个中文手册页逐段对照英文原文（`doc/*.texi`），检查漏译、误译、术语一致性
（依 `doc/zh_CN/TERMS.md`）与事实性错误（数值、宏名、选项、文件路径），并直接
修正中文页。可执行的 `@example` 命令均实际运行并与手册记载的输出比对（见下文
"示例运行"）。事实性内容另由 `tests/docfacts/` 探针与 `check_doc_facts.py` 的
require/forbid 规则覆盖，本任务门禁 `check_doc_facts.py --task ZH-REV-PPEXT`
通过；结构门禁 `check_zh_doc.py`（八个文件）通过。

## 各文件审查结果

### pp.texi
逐段对照英文原文全文（翻译的各阶段：行拼接、记号化、指令处理、宏展开、
`#include` 搜索路径、`#embed` 等）。未发现漏译、误译、术语或事实错误，未改动。
核对内容：阶段顺序与英文一致；`@xref`/`@menu` 目标存在；诊断消息 samp 原文
逐字一致；术语依 `TERMS.md`（预处理指令、翻译单元等）。

### pp-macros（pp-macros.texi）
逐段对照英文原文全文（定义/取消定义、类对象与类函数宏、实参分割、字符串化、
记号粘贴、可变参数宏与 `__VA_OPT__`、重新扫描与隐藏集、宏体中的动态内建宏、
预定义宏表、命令行 `-D`/`-U`）。修正 3 处：

1. **重复短语**：`##` 一节诊断引用后残留了重复的中文释义"不能出现在宏展开的
   两端"（诊断 samp 本身已表达该含义，英文原文无对应文字），已删。
2. **路径错误**：动态内建宏一节实现引用 `C23/Macro.lean` 应为
   `C23/PP/Macro.lean`（英文原文及仓库实际文件均为 `C23/PP/Macro.lean`），已改。
3. **漏译半句**：`__TIME__` 条目缺"同一规则"（英文原文 "same rule"，指与
   `__DATE__` 同一条款允许实现定义值），已补。

另核对：预定义宏表全部数值（`__STDC_VERSION__` 202311L、`__DEC64_MIN_EXP__`
(-382)、`__DEC128_MANT_DIG__` 34 等）与英文一致；`-D`/`-U` 与受保护宏名的
交互描述一致。示例运行见下文。

### extensions（extensions.texi）
逐段对照英文原文全文（GNU 兼容范围、语句表达式、`__builtin_va_list`、可变实参
内建、带检查算术、位操作、浮点常量内建、优化提示、常量表达式内建、动态栈分配、
`offsetof`、GNU typeof、表达式上的 `__alignof__`、类型查询内建、不支持的 GNU 扩展）。
发现并修正 9 处：

1. **残留英文单词**：语句表达式一节"作用于外围函数的 enclosing 循环或
   `switch`"中的 "enclosing" 未翻译，已删（英文原文 "the enclosing loop or
   switch of the surrounding function"，中文"外围函数的循环或 switch"已完整）。
2. **文件路径错误 3 处**：`__builtin_frame_address`/`__builtin_return_address`、
   `__builtin_expect`、`__builtin_alloca` 三处的实现引用 `C23/Builtins.lean`
   均应为 `C23/IR/Builtins.lean`（英文原文及仓库实际文件），已改。
3. **文件路径错误**：GNU typeof 一节表达式操作数语义的实现引用
   `C23/Sema/Type.lean` 应为 `C23/Sema/Decl.lean`，已改。
4. **目标名错误**：`__typeof_unqual__` 和 `__typeof_unqual` 等价于
   `__typeof_unqual` 应为等价于 `typeof_unqual`（英文原文如此；原译文把目标
   写成了自身之一），已改。
5. **漏译半句**：`offsetof` 条目缺"为一个 `unsigned long` 类型的整数常量
   表达式"（英文原文 "as an integer constant expression of type
   `unsigned long`"），已补。
6. **拼写错误 2 处**：GNU 属性说明符一节与"不支持的 GNU 扩展"一节的
   `@command{cc}` 应为 `@command{c23cc}`（原文均为 c23cc），已改。

### ext-attributes（ext-attributes.texi）
逐段对照英文原文全文（属性语法、被解释的属性：noreturn/weak/alias/section/
format/constructor/destructor/used/unused/always_inline/noinline/aligned/packed/
cleanup，无效果属性列表，属性诊断）。修正 1 处：

1. **形参名不一致**：`format` 属性条目写作
   `format(@var{archetype}, @var{string-index}, @var{first-to-check})`，原文
   及本页下一条目均为 `@var{fmt-index}`、`@var{first-arg}`，已统一。

另核对：`cleanup` 一节的求值顺序、逆序清理、`-fpermissive` 行为描述与英文一致；
诊断示例（`'frobnicate' attribute directive ignored`、enum 上的 packed 警告）
与英文一致。本页无可执行示例。

### ext-asm（ext-asm.texi）
逐段对照英文原文全文（基本/扩展 asm、asm goto、约束、模板修饰符、限制）。
发现并修正 3 处：

1. **漏译示例与引导句**："asm goto 标号"一节缺少一般形式的 `@example`
   （`__asm__ @var{qualifiers} goto ("@var{template}" : @var{outputs} :
   @var{inputs} : @var{clobbers} : @var{labels});`）及其引导句"模板可以跳转到
   以一个尾随冒号分隔列表给出的 C 标号"，已按英文原文补齐。
2. **漏字**："`asm goto` 隐式 volatile"缺"是"，已改为"是隐式 volatile"。
3. **措辞**：`x` 约束条目"通过一个同大小的暂存槽位 pun 传递"改为"以 punning
   方式经一个同大小的暂存槽传递"（原句生造且丢掉 punning 术语）。

### asm（asm.texi）
逐段对照英文原文全文（汇编器输入语法、输出格式、ELF 生成、与链接器的接口）。
未发现漏译、误译、术语或事实错误，未改动。核对内容：诊断消息原文逐字一致；
`@xref` 目标存在；术语依 `TERMS.md`。本页无可执行示例。

### asm-insns（asm-insns.texi）
逐段对照英文原文全文（指令集总述、操作数语法、数据传送、算术、移位/循环、
乘除、控制转移、条件置位/传送、交换与位指令、整数-浮点转换、标量 SSE、x87、
与 GNU as 对照的编码验证、不支持的指令）。未发现漏译、误译或事实错误；修正
1 处：

1. **措辞偏差**：x87 一节"在本目标上 `long double` 是 80 位扩展格式"应为
   "80 位 x87 格式"（英文原文 "the 80-bit x87 format on this target"），已改。

另核对：全部操作码数值（C7/B8、83/04/05/80/81、D0/D1/C0/C1、6B/69、EB/70+cc、
0F 0B/F4/CC/0F AE F8-E8-F0/F3 90/0F A2/0F 31、6E/7E/D6）与英文版一致；助记符
清单逐条一致。示例片段（`shlq $3, %rax`、`shrq %cl, %rax`、`sarb $1, (%rdi)`、
`movabsq`、`rep movsb`、`nop`、`ud2`）经 `c23cc -c` 汇编通过。

### c23ar（c23ar.texi）
逐段对照原文全文（调用约定、三个命令、归档格式、符号索引、诊断与退出
状态、限制与 GNU 兼容性）。未发现漏译、误译、术语或事实错误，未改动。核对
内容：60 字节头字段表（name 16/mtime 12/uid 6/gid 6/mode 8/size 10/fmag 2）
与英文一致；诊断 samp 原文逐字一致；`--version` 行格式一致。示例运行见下文。

## 示例运行

构建：`./scripts/setup_workspace.sh` 成功（workspace ready）；`lake build`
376 个目标全部通过；`python3 scripts/build_libc.py --cc c23cc` 退出码 0，
生成 `build/sysroot/{include,lib}`（示例链接 libc 所需）。

以下探针均在 `../probe/` 下用 `.lake/build/bin/c23cc`（`--sysroot=build/sysroot`）
编译并运行，输出与手册记载逐字比对：

- 扩展 asm 求和示例（`__asm__ ("addq %1, %0" : "+r"(a) : "r"(b))`）：
  程序输出 `9`，与手册注释一致。
- asm goto 示例（`__asm__ goto ("movl $5, %0\n\tjmp %l1" ...)`）：
  返回值 `5`，与手册注释一致（直落路径的 `r = 7` 被跳过）。
- `%b` 尺寸修饰符示例（`addb %b1, %b0` 配 `"+a"(a)`）：`0xff + 2` 回绕为 `1`，
  返回值 `1`，与手册注释一致。
- 宏展开示例（`-E` 输出）：`ADD(1, 2)` 与跨行调用均展开为 `1 + 2`；`WRAP()`
  展开为 `[ ]`；`CAT(1, 2)`→`12`、`CAT(x, )`→`x`、`CAT(, y)`→`y`；
  `S(  x   y  )`→`"x y"`、`S("a\b")`→`"\"a\\b\""`、`S()`→`""`；
  `STRV(1, 2, 3)`→`"1, 2, 3"`；`__LINE__` 经 `#define HERE __LINE__` 报告
  使用行号。全部与手册一致。
- 诊断示例：空括号调用 `PAIR()` 报 `macro "PAIR" passed 1 argument(s) but
  takes 2`；重定义报 `'V' macro redefined`；`#define X(a) a ##` 报
  `'##' cannot appear at either end of a macro expansion`。行号、措辞与手册一致。
- c23ar 示例：`c23ar rcs libt.a m1.o m2.o` 创建归档；`c23ar t libt.a` 按文件
  顺序列出 `m1.o`、`m2.o`；`c23ar x libt.a` 抽取成员；对不存在的归档执行
  `t` 触发手册记载的未捕获 I/O 异常 `no such file or directory (error code: 2)`。

## 发现但未修改（不在本任务拥有的文件内）

无。八个页面对应的英文原文未发现需要改动英文侧的问题；本任务也未发现
其他任务拥有的文件中存在与本次审查相关的事实错误。

## 门禁

- `python3 scripts/check_zh_doc.py`（八个文件）：通过，0 失败。
- `python3 scripts/check_doc_facts.py --task ZH-REV-PPEXT`：通过
  （131 个事实、159 项检查、0 失败）。

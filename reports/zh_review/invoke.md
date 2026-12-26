# ZH-REV-INVOKE 审查记录 —— 中文手册交叉审查：调用 c23cc、链接、目标平台、快速入门、缺陷报告、两份 man 页

非译者交叉审查：把 `doc/zh_CN/` 下 INVOKE 组的 22 个中文手册页与两份 man 页逐段对照英文原文
（`doc/*.texi`、`doc/*.1`），检查漏译、误译、术语一致性（依 `TERMS.md`）与事实性错误（数字、
宏、选项、路径），并直接修正中文页。所有含 shell 命令的 `@example`/`@smallexample` 块中的命令
均已实际运行（用 `.lake/build/bin/c23cc`、`c23ar`，main@6ae76b0），输出与手册记载一致；纯 C
源码块按原文逐字节比对。事实性内容另由 `tests/docfacts/` 探针与 `scripts/check_doc_facts.py`
的 require/forbid 规则覆盖，本任务门禁 `check_doc_facts.py --task ZH-REV-INVOKE` 通过。

## 核对方法

- 每对文件逐段对照：先全文通读，再机械比对（`@node`/`@menu` 目标、`@opindex`/`@findex`、
  `@example`/`@smallexample` 块逐字节 diff、`@option`/`@samp`/`@code`/`@file`/`@var` 实参
  多重集、限定词 may/must/only/never/always 逐句核对）。
- 术语以 `doc/zh_CN/TERMS.md` 为准，重点核对全手册唯一出现的译法（弱符号、降级、三合字符、
  位置无关、超对齐、共享对象/共享库的区分）。
- 技术事实用构建产物实测：错误/警告消息串、`--version`/`--help` 输出、`-std=` 支持列表、
  `-Wall`/`-Werror` 警告文本与列号、DWARF 行号表、`-fPIC`/`-shared` 产物类型。

## 各文件审查结果

### bugs.texi
逐段对照全文（报告缺陷前的自查清单、报告应含内容、最小化用例、参照编译器、仓库测试格式、
提交地址）。核对：`c23cc --version` 实测输出与手册一致（`c23cc (lean-c23) 0.1` +
`There is NO WARRANTY, to the extent permitted by law.`）；oracle 对比示例为流程示意，
runtime 上无系统 gcc，c23cc 侧流程已实测；`--help` 与 `c23ar` 误用时打印的 bug 报告地址
实测一致。无问题，未改动。

### invoke-assembler.texi
逐段对照全文（内建汇编器、无汇编器选项、`-Wa,` 透传警告、`.S` 不支持）。无问题，未改动。

### invoke-codegen.texi
逐段对照全文（`-fPIC`、代码生成选项）。修正 1 处术语：`extern 声明和 weak 符号` →
`extern 声明和弱符号`（TERMS.md §5/§18：weak symbol = 弱符号，全手册唯一一处不一致）。

### invoke-debug.texi
逐段对照（`-g`、DWARF 4、行号表、`.debug_frame`、限制）。核对：DWARF 4、`-g` 实测生成
`.debug_line` 行号表（readelf decodedline 输出与手册描述一致）。无问题，未改动。

### invoke-developer.texi
逐段对照全文（`--emit-ir` 文本格式、开发者选项）。核对 IR 示例块与原文逐字节一致。无问题，
未改动。

### invoke-directory.texi
逐段对照全文（`-I`/`-L`/`--sysroot`/`C23_SYSROOT`、查找顺序）。核对：`-v` 实测打印
`c23cc: sysroot: <路径>`，与手册一致。无问题，无改动。

### invoke-diagnostics.texi
逐段对照全文（多错误报告、`-fmax-errors`、`-Wfatal-errors`、诊断格式化选项不存在）。
修正 2 处：`c23cc 没有用于重新格式化…` 补回 `@command{}` 标记（原文有）；末段
`使用警告前缀` → `使用同样的前缀`（原文 "the same prefix" 的限定词被漏译）。
错误消息串（`no input files`、`unknown option '-Zfoo'`、`unsupported input file`、
`cannot specify -o with -c, -S or -E and multiple source files`、`cannot find -lfoo`）
全部实测一致。

### invoke-dialect.texi
逐段对照全文（`-std=` 方言、`__STDC_VERSION__` 取值、三合字符、`-f`/`-m` 选项族）。
修正 1 处漏译：`-shared` 一句后补回原文的 `it cannot be combined with -static, in either
order`（`它不能与 -static 组合使用，无论先后顺序`）。`-std=c99` 报错串实测一致
（`unsupported -std value 'c99' (supported: c11, c1x, …)`）。

### invoke-env.texi
逐段对照全文（`C23CC`/`C23_SYSROOT` 等环境变量）。无问题，无改动。

### invoke-diagnostics 之外的 INVOKE 组页面（invoke.texi）
逐段对照全文（驱动一步完成、十一个选项组、管道各阶段）。修正 2 处：`#include` 查找顺序
两处把「包含该指令的文件所在目录」误译为「被包含文件所在的目录」（含义颠倒，已按
invoke-directory.texi 的既有表述改正）；`lowering 为 IR` → `降级为 IR`（TERMS.md §5）。
核对：十一个选项组、`-m32/-m16/-mx32/-march=native` 错误串、DWARF 4。

### invoke-link.texi（invoke-link.texi）
逐段对照全文（`-l`/`-L`、静态库提取、共享对象链接）。修正 6 处术语：Shared Libraries 一节
6 处 "shared object" 误作「共享库」，统一改为「共享对象」（TERMS.md 一词一译；"shared
library" 保留「共享库」，与 link.texi 一致）。

### invoke-optimize.texi
逐段对照全文（`-O0/-O1/-O2/-O3` 映射、SSA、基准表）。核对：15 个基准数字与原文一致，
`@smallexample` 逐字节一致。无问题，无改动。

### invoke-overall.texi
逐段对照全文（总体选项 `-c/-E/-S/-fsyntax-only/-x/-save-temps/-pipe/-o/-v/--version/--help`、
输出文件名规则）。核对：`--version`/`--help` 实测输出与手册一致；全部错误消息串实测一致；
限定词（必须/仅/任何诊断）完整。无问题，无改动。

### invoke-preprocessor.texi
逐段对照全文（`-E`、`-include`/`-imacros`、`-dM`/`-dD`、`-P`/`-C`）。补回 1 处漏译：
`-include`/`-imacros` 条目缺「因此输出只是输入文件自身的文本」从句，已按原文补上。

### invoke-warning（invoke-warning.texi）
逐条对照全部 `-W` 选项条目与示例。修正 4 处：示例块 `six.c:5:3` → `six.c:5:9`（列号与
英文原文不符；实测 `-Wall -Wextra` 对 six.c 的输出确认 5:9）；`-Wshift-count-overflow`
「超出」→「不小于」（原文 not smaller than，等于宽度也诊断）；2 处 `三符组` → `三合字符`
（TERMS.md §2）；`警告处理之前` → `警告遍之前`（pass = 遍，与本文件其他处一致）。

### invoke-warning-format（invoke-warning-format.texi）
逐条对照 `-Wformat` 族条目。修正 1 处：`-Wformat-nonliteral` 条目「因而」→「且」
（原文 and，前后为并列限定而非因果）。

### target.texi
逐段对照全文（目标平台总览、菜单）。修正 5 处：菜单两条目描述被简化成节点标题，按英文
菜单描述补回（`LP64：大小、对齐、结构布局`、`寄存器使用、实参传递、返回值`）；SSE2 一处
漏译补回；2 处术语（`非地址无关` → `非位置无关`、`过度对齐` → `超对齐`，TERMS.md）。

### target-abi（target-abi.texi）
逐段对照全文（psABI 分类、寄存器传参、栈布局、varargs）。修正 4 类：事实错误 1 处
（`@code{irTy}` → `@code{irTyOf}`，与 `C23/IR/LowerMonad.lean:16` 的真实定义一致）；
术语 3 类——`oracle` → `参照实现`、`lowering 调用` → `把调用降级（lowering）`、
`变参` → `可变参数`（5 处，含 `@subsection`/`@cindex`）、`八字节` → `八字节单元`
（29 处，TERMS.md：eightbyte = 八字节单元，与 invoke-machine.texi 一致；顺带修正
一处既有笔误 `八字字节取`）。

### target-syscall（target-syscall.texi）
逐段对照全文（syscall 约定、`_start`、AT_* 向量表、87 个 syscall 名/号对全部核对一致）。
修正 12 处：漏译 1 处（`@subsection 程序终止` → `程序终止序列`，原文 Program
Termination Sequence）；术语 11 处——`裸` → `原始`（raw system call = 原始系统调用，
8 处）、`包装(函数/层)` → `封装`（wrapper = 封装，9 处，与 libc-basic.texi 一致）、
`变参函数` → `可变参数函数`。

### quickstart.texi
逐段对照全文，全部可执行示例逐一实测（见下节运行记录）。修正 1 处：`-include`/`-imacros`
条目 "and otherwise ignored" 被译为「其余行为不变」，含义不符，改为「其余情况下被忽略」。
另核对：`三处不同错误`（three separate mistakes）、`@dfn{sysroot}（系统根）` 保留、
菜单「各种输出模式」为无害增补——均标记不改。

### man 手册页（c23cc.1）
逐节对照 `.SH`/`.SS`/`.TP` 结构、选项列表、ENVIRONMENT/FILES/EXIT STATUS/BUGS/SEE ALSO。
修正 23 处：漏译 2 处（补回缺失的 `.SS 调试选项` 小节标题；补回缺失的 `.TP` 条目
`-Wp,-MD,file、-Wp,-MMD,file` 及其正文）；事实错误 1 处（`.BR \-extra` →
`.BR \-Wextra`，原文为 "-Wall (-W enables -Wextra)"）；一处误译（ENVIRONMENT 一节
"which other compilers consult" 的非限定从句被错误限定为仅修饰 locale 变量，已改为
修饰整个变量列表）；术语 17 处——`.SS` 小节标题按 invoke-*.texi 各章标题统一译出
（总体选项、C 方言、预处理器、诊断消息格式、目录、链接、优化、代码生成、开发者、警告、
机器相关、未识别的；`.SH` 环境变量/文件/退出状态/缺陷），交叉引用 `"Preprocessor
Options"` → `"预处理器选项"`，`三联词` → `三合字符`（2 处，TERMS.md）。
结构计数核对：.SH 9/9、.SS 13/13、.TP 57/57、.PP 5/5；选项名集合与英文页完全一致。

### man 手册页（c23ar.1）
逐节对照，全部 7 个归档头字段字节数（16/12/6/6/8/10/2）、全部成员错误与归档错误消息串、
全部数字（60 字节头、15 字符名、退出状态 0/1）核对一致。无问题，无改动。

## 示例运行记录

- `c23cc --version`、`c23cc --help`、`c23cc -v hello.c -o hello`：输出与手册一致。
- quickstart 全部可执行示例：hello 编译运行（`hello, world`）、多文件 `2 + 3 = 5`、
  `__STDC_VERSION__` 默认/`-std=c23`/`-std=c17`/`-std=c11` 输出、`-Wall` 三条警告与
  `-Wall -Werror` 三条错误（文本、行:列、`[-W…]` 标志逐字一致）、`-S` 汇编头几行、
  `-E` 前两行、`-O0`/`-O2` `grep -c call`（2/0）、静态库 triple(14)=42、`c23ar rcs/t`、
  `-g` + readelf decodedline、`-fPIC -shared` 产出 ET_DYN、`-fPIC -c`。
- 错误消息示例（invoke-diagnostics/dialect/overall/warning）：全部实测一致。
- six.c `-Wall -Wextra`：六条警告逐字一致（含 5:9 列号）。

## 发现但不归本任务处理的问题

- link.texi（英文原文）：`seven output classes` 与实际枚举的 5 个 `@item` 不符——中文
  如实照译，疑英文原文笔误，建议由 DOC-INV-LINK 组核对。
- 其余未发现需要他人处理的问题。

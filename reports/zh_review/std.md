# ZH-REV-STD 审查记录 —— 中文手册交叉审查：standards / c23-features / limitations / overview

非译者交叉审查：把 `doc/zh_CN/` 下 `standards.texi`、`c23-features.texi`、
`limitations.texi`、`overview.texi` 四个中文手册页逐段对照英文原文（`doc/*.texi`），
检查漏译、误译、术语一致性（依 `doc/zh_CN/TERMS.md`）与事实性错误（章节号、宏名、
选项、文件路径、数值），并直接修正中文页。可执行的 `@example`/`@smallexample` 命令
均实际运行并与手册记载的输出比对（见下文"示例运行"）。事实性内容另由
`tests/docfacts/` 探针与 `scripts/check_doc_facts.py` 的 require/forbid 规则覆盖，
本任务门禁 `check_doc_facts.py --task ZH-REV-STD` 通过；结构门禁
`check_zh_doc.py`（四个文件）通过。

## 各文件审查结果

### standards.texi
逐段对照英文原文全文（标准一致性总述、`__STDC__`/`__STRICT_ANSI__`、C11/C17 模式、
可选特性、附录 F/G/H/K、十进制浮点、宿主/独立实现、章节映射表）。发现并修正 3 处：

1. **整段漏译（最严重）**：`__STDC__` 段之后缺少整个"C11 和 C17 模式"块——引导句
   （C11/C17 模式下按所选修订版应用规则，如 GCC 同一选项）、四项 `@itemize`
   （空括号无原型函数；`bool`/`nullptr` 等在 C11 模式是普通标识符而 C11 关键字拼写
   及头文件宏可用；不识别数字分隔符与 `u8` 字符常量、`auto` 只是存储类说明符；
   二进制常量/`[[]]`/`typeof`/`_BitInt` 作为扩展被接受，`-pedantic` 报告、
   `-pedantic-errors` 拒绝），以及"C99 及更早版本被拒绝、以状态 1 退出、测试套件
   `tests/c/p2/c11` 与 `tests/c/p2/std`"整段。已按英文原文补齐。
2. **漏译半句**：附录 G 一节句尾缺"且附录要求的特殊值行为（G.5、G.6）尚未经过验证"
   （英文原文 `doc/standards.texi:213-214` "has not been verified"），已补。
3. **章节号错误**：映射表中"第 6.10 节（预处理指令）"应为"第 6.4 节（词法文法）"
   （英文原文为 6.4 Lexical grammar），已改正。

另核对：宏名 `__STDC_IEC_60559_COMPLEX__`/`__STDC_IEC_559_COMPLEX__`、K.3 的 67 个
函数计数、`@pxref` 目标（POSIX Process and Signal Extensions、Complex、
Bounds-Checking Interfaces）。本页无可执行示例。

### overview.texi
逐段对照英文原文全文（约 11.7 KB：工具链组成、快速上手、选项总览、目标平台）。
未发现漏译、误译、术语或事实错误，未改动。核对内容：快速上手 `@example` 会话逐条
运行（见下）；`--version` 输出与手册一致；`@xref`/`@menu` 目标存在；术语依
`TERMS.md`（二合字符、常用算术转换等）；文件与路径引用（`hello.c`、`c23cc`）。

### c23-features.texi
逐段对照全文（C23 词法元素、预定义常量、`_BitInt`、复数类型、`thread_local`、
`auto`、`typeof`、`constexpr`、`alignas`/`alignof`、`static_assert`、空初始化器、
复合字面量、VLA、无名参数、标签重定义、固定底层类型枚举、零长度数组、C23 常量
表达式、诊断、预处理指令、不支持特性）。修正的漏译/错误：

1. 关键字一节漏译保留字句（`_Atomic`、`_BitInt`、`_Complex`、`_DecimalNN`、
   `_Generic`、`_Imaginary`、`_Noreturn` 被识别；其中 `_BitInt`、`_Atomic` 限定符、
   `_Complex` 被类型系统接受），已补。
2. `nullptr` 一节漏译测试列表句（`lang/c23decl/nullptr-basic` 等四项），已补。
3. `auto` 一节漏译拒绝情形句（无初始化器、原型中、文件作用域
   `error: not inside a function`），已补。
4. `typeof` 一节漏译 GNU 拼写（`__typeof__` 等）与"用作标识符被拒绝"负向测试及
   测试列表，已补。
5. 固定底层类型枚举一节漏译取值/大小与前向声明句及五项测试，已补。
6. `alignas`/`alignof` 一节漏译"在类型名上受支持"、对表达式应用 `_Alignof` 的限制
   句及三项测试，已补（该限制句与英文原文一致；其事实状态见下文"发现但未修改"）。
7. 零长度数组一节示例 `int f[0];` 应为 `int f[1 && 0];`（英文原文如此），已改；
   已用探针验证 `int f[1 && 0];` 可编译且 `sizeof` 为 0。
8. 术语：`二合字母` → `二合字符`（`@cindex`、条目名与正文共 3 处）；正文残留英文
   "usual arithmetic conversions" → `常用算术转换`。
9. 转义一节"不完整十六进制转义"应为"超出类型范围的十六进制转义"（对应测试名
   `lex_char_hex_escape_out_of_range`）。
10. 诊断列表中重复的 `neg/c23/lex_int_bin_bad_digit` 应为
    `neg/c23/lex_int_hex_no_digits`，已改。
11. `#embed` 一节测试名 `e03_embed_prefix_suffix` 应为 `e03_embed_if_empty`。
12. `#if` 中 `true`/`false` 一句补上限定"在不是宏形参时"（与英文原文一致）。

### limitations（limitations.texi）
逐段对照全文（优化器、诊断、调试信息、PIC 与共享库、`_BitInt`、十进制浮点偏差、
运行时库、已知失败测试）。修正：

1. 优化级别：漏掉裸 `@option{-O}`（与 `-O1` 同级），并漏译"更高数字级别被接受并
   封顶"句，已补。
2. 级别 2 流水线末项"过程间常量传播"应为"SSA 和 CFG 清理"（英文原文 SSA and CFG
   cleanup），已改。
3. `-W` 段漏译"未知选项产生警告后除此之外被忽略"与"检查集合远小于 GCC、没有
   `-Wextra`"两句，已补。
4. "没有修复提示或 note 诊断"条目缺 `@strong{}` 加粗（英文原文为强调项），已补。
5. 路径错误 3 处：`C23/Dwarf/Dwarf.lean` → `C23/Asm/Dwarf.lean`；
   `C/ELF/ELF.lean` → `C23/Elf/Exec.lean`；`C/Limits.lean` →
   `C23/Core/Types.lean`（均按仓库实际文件核对）。
6. 错误恢复段实现引用 `C23/Driver/Driver.lean, compileTranslationUnit` 应为
   `C23/Driver/Main.lean, compileC`，已改。
7. PIC 一节"只依赖 libc"应为"只依赖 Linux 内核系统调用接口"（与英文原文及
   `docs/DESIGN.md` 一致），并漏译"共享对象受支持"整段（`-shared` 链接 `ET_DYN`、
   `-fPIC`/`-fpic` 选择 PIC 代码生成），已补。
8. `-pie` 条目整条漏译（`-pie`/`-fPIE`/`-fpie` 被警告并忽略，可执行文件总是静态
   非 PIE），已补。
9. `_BitInt` 一节补上 `__STDC_HOSTED__` 句的实现引用 `C23/PP/Types.lean`。
10. `abort` 句双重否定"不再不因信号而死"应为"不因信号而死"，已改。
11. 已知失败测试一节漏译规模句：测试套件含 5611 个测试程序（不计 `aux`），
    5609 个在 `c23cc` 棘轮列表且全部通过，已补。

## 示例运行

- `lake build`（setup 流程）：构建成功，workspace ready（提交 6ae76b0）。
- `python3 scripts/build_libc.py --cc c23cc`：退出码 0，生成
  `build/sysroot/{include,lib}`。
- 快速上手会话：`c23cc hello.c -o hello && ./hello` 输出 `hello, world`，与手册
  一致；`c23cc --version` 输出 `c23cc (lean-c23) 0.1` 与 NO WARRANTY 两行，与手册
  一致。
- 探针：`int f[1 && 0];` 编译通过且 `sizeof` 为 0（零长度数组条目）；手册
  `s08_alignof_expr` 用 `run_tests.py --suite lang --filter s08_alignof_expr` 运行
  通过（输出 `4 8 4`，与 `.expected` 一致）。

## 发现但未修改（不在本任务拥有的文件内）

英文原文 `doc/c23-features.texi` 关于 `alignas`/`alignof` 的一节声称"对表达式应用
`_Alignof` 不受支持（测试 `lang/struct/s08_alignof_expr` 期望 GNU 扩展，会以
`error: expected '('` 失败）"。实测当前构建：带括号与不带括号形式均被接受，
`run_tests.py --suite lang --filter s08_alignof_expr` 通过（输出 `4 8 4`，与
`.expected` 文件一致），即该测试现已通过、GNU 扩展形式受支持，英文原文的这句已
过时。中文页按翻译一致性原则保持与英文原文相同的表述，未改动；建议由英文手册的
负责方更新该句后，中文页再同步。

## 门禁

- `python3 scripts/check_zh_doc.py doc/zh_CN/standards.texi
  doc/zh_CN/c23-features.texi doc/zh_CN/limitations.texi
  doc/zh_CN/overview.texi`：通过（4 个文件，0 警告）。
- `python3 scripts/check_doc_facts.py --task ZH-REV-STD`：通过（131 条事实、
  109 项检查）。

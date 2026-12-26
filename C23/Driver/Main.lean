/-
  C23.Driver.Main — `c23cc` driver: runs the pipeline per input and links. Never spawns external
  processes (self-contained toolchain; enforced by scripts/check_selfcontained.py).
  Sysroot: `--sysroot=D`, else `$C23_SYSROOT`, else `<dir of c23cc>/../../../build/sysroot`.
  The sysroot provides `include/` (system headers) and `lib/crt1.o`, `lib/libc.a`.

  Link inputs: `.c` (compiled), `.s` (assembled), `.o` (read), `.a` (archives, members pulled on
  demand). `-l NAME` searches `-L` dirs then the sysroot `lib/` for `libNAME.a`; the default
  library `libc.a` is linked last unless `-nostdlib`. Startup code `crt1.o` (or a builtin `_start`)
  is linked first unless `-nostartfiles`/`-nostdlib`.

  OWNER: task PH2-DRIVER (ELEC-500). STATUS: full driver — `-E`/`-S`/`-c`/link, `.o`/`.a`/`-l`/`-L`
  inputs, default crt1.o + libc.a, multi-file, `-o` rules, diagnostics `file:line:col: error: msg`
  and exit status 1 on error, `--version` and `--help` (GNU Coding Standards §4.8/§4.9); phase 2:
  driver-level option warnings are printed before compilation starts.
-/
import C23.Driver.Options
import C23.PP.Directive
import C23.PP.Print
import C23.Lex.Literal
import C23.Parse.Main
import C23.Sema.Main
import C23.IR.Main
import C23.IR.Verify
import C23.IR.Print
import C23.Opt.Main
import C23.CG.Main
import C23.Asm.Assemble
import C23.Asm.Parse
import C23.Asm.Print
import C23.Elf.Rel
import C23.Elf.Exec
import C23.Elf.Dyn
import C23.Link.Main
import C23.Link.Dyn
import C23.Link.StaticPie
import C23.Link.Ar

namespace C23.Driver
open C23.X86

/-- The `c23cc --version` output (GNU Coding Standards §4.8; `versionText` in
    `C23.Driver.Options` holds the shared constants). -/
def version : String := versionText "c23cc"

/-- The `c23cc --help` output (GNU Coding Standards §4.9): a usage line, the options grouped by
    class as in the Info manual, and the bug-reporting address as the last line. -/
def helpText : String :=
  String.intercalate "\n"
    ["Usage: c23cc [options] file...",
     "C23 compiler driver: preprocessing, compilation, assembly and linking in one process;",
     "it never runs another program.",
     "",
     "Overall options:",
     "  -E                 preprocess only; write the preprocessed source",
     "  -S                 stop after code generation; write assembly output",
     "  -c                 compile and assemble; write a .o file, write no executable",
     "  -fsyntax-only      stop after semantic analysis; diagnostics only",
     "  -o FILE            write the output to FILE",
     "  -v                 print progress information (the sysroot) to stderr",
     "  --version          print version information and exit with status 0",
     "  --help             print this help and exit with status 0",
     "",
     "C dialect options:",
     "  -std=STD           select the standard: c11, c17, c23 and their gnu spellings",
     "                     (default gnu23); c89/c99 are not supported",
     "  -pedantic          warn about ISO-conformance issues",
     "  -pedantic-errors   make pedantic diagnostics errors",
     "  -w                 suppress all warnings",
     "",
     "Warning options:",
     "  -Wall              enable the common warnings",
     "  -Wextra            enable the extra warnings",
     "  -Werror            make warnings errors",
     "  -Wfatal-errors     stop after the first error",
     "  -fmax-errors=N     stop after N errors",
     "  -Wno-FOO           disable warning FOO; an unknown -WFOO produces a warning",
     "",
     "Optimization and code generation options:",
     "  -O0                no optimization (default)",
     "  -O1, -O2, -O3      optimization levels (two levels are implemented)",
     "  -g                 generate debug information",
     "  -g0                do not generate debug information",
     "  --emit-ir          print the intermediate representation to stderr",
     "  -ftls-model=MODEL  thread-local storage model: local-exec or initial-exec",
     "",
     "Preprocessor and directory options:",
     "  -D NAME[=VALUE]    predefine NAME as a macro",
     "  -U NAME            undefine NAME",
     "  -I DIR             add DIR to the quote include search path",
     "  -isystem DIR       add DIR to the system include search path",
     "  -iquote DIR        add DIR to the quote-only include search path",
     "  -idirafter DIR     add DIR after the system include directories",
     "  -nostdinc          do not search the system include directories",
     "  --sysroot=DIR      use DIR as the sysroot (its include/ and lib/)",
     "  -include FILE      pre-include FILE (searched like \"...\" includes)",
     "  -imacros FILE      pre-include FILE for its macros only (output discarded)",
     "  -undef             do not predefine the standard system macros",
     "  -dM                print all predefined macros instead of the output (-E)",
     "  -dD                keep #define and #undef lines in the -E output",
     "  -dI                keep #include lines in the -E output",
     "  -P                 no-op (accepted for compatibility)",
     "  -pipe              no-op (accepted for compatibility)",
     "  -H                 print the name of each header file to stderr",
     "  -trigraphs         translate trigraph sequences",
     "  -M, -MM            print a make dependency rule instead of compiling",
     "  -MD, -MMD          like -M, but also compile; writes NAME.d",
     "  -MF FILE           write the dependency output to FILE",
     "  -MT TARGET         use TARGET as the dependency rule target",
     "  -MQ TARGET         quote TARGET for make",
     "  -MP                add phony targets for each dependency",
     "  -MG                treat missing headers as generated files",
     "  -x LANG            treat inputs as LANG: c, none or assembler",
     "",
     "Linker options:",
     "  -L DIR             search DIR for -l libraries",
     "  -l LIB             link with libLIB.a",
     "  -shared            build a shared library (ET_DYN); no startup code or libc is linked",
     "  -pie               build a static position-independent executable (ET_DYN); needs rcrt1.o",
     "  -no-pie            link a non-PIE executable (the last of -pie/-no-pie wins)",
     "  -static-pie        like -pie (c23cc always links statically)",
     "  -fPIE, -fpie       position-independent code for a -pie executable (implied by -pie)",
     "  -fno-pie, -fno-PIE disable PIE code generation (the last -f...pie option wins)",
     "  -nostdlib          do not link the startup code or libc",
     "  -nostartfiles      do not link the startup code",
     "",
     "Report bugs to: " ++ bugReportUrl] ++ "\n"

/-- Minimal startup code used when the sysroot has no crt1.o (or with -nostartfiles absent but no libc yet):
    `_start: xor %ebp,%ebp; mov (%rsp),%rdi; lea 8(%rsp),%rsi; lea 8(%rsi,%rdi,8),%rdx; and $-16,%rsp;
     call main; mov %eax,%edi; mov $231,%eax; syscall` -/
def builtinStart : AsmProgram :=
  let r (x : Reg) : Opnd := .reg (.phys x)
  #[.section .text, .globl "_start", .symType "_start" .func, .label "_start",
    .instr (.alu .xor .w32 (r .rbp) (r .rbp)),
    .instr (.mov .w64 (r .rdi) (.mem { base := .reg (.phys .rsp) })),
    .instr (.lea .w64 (.phys .rsi) { base := .reg (.phys .rsp), disp := 8 }),
    .instr (.lea .w64 (.phys .rdx) { base := .reg (.phys .rsi), index := some (.phys .rdi, 8), disp := 8 }),
    .instr (.alu .and .w64 (r .rsp) (.imm (-16))),
    .instr (.call (.sym "main")),
    .instr (.mov .w32 (r .rdi) (r .rax)),
    .instr (.mov .w32 (r .rax) (.imm 231)),
    .instr .syscall]

def die {α : Type} (msg : String) : ExceptT String IO α := throw s!"c23cc: error: {msg}"

def liftC {α : Type} (r : CResult α) : ExceptT String IO α :=
  match r with
  | .ok a => pure a
  | .error d => throw d.render

def fileExists (p : String) : IO Bool := System.FilePath.pathExists p

def defaultSysroot (o : Options) : IO (Option String) := do
  if let some s := o.sysroot then return some s
  if let some s ← IO.getEnv "C23_SYSROOT" then return some s
  let app ← IO.appPath
  match app.parent.bind (·.parent) |>.bind (·.parent) |>.bind (·.parent) with
  | some root =>
    let sr := root / "build" / "sysroot"
    if ← sr.pathExists then return some sr.toString else return none
  | none => return none

/-- Phase 2: the options every stage sees. -/
def langOf (o : Options) : LangOpts := { o.lang with optLevel := o.optLevel }

def ppConfig (o : Options) (file : String) (sysroot : Option String) : PP.PPConfig :=
  let dir := (System.FilePath.mk file).parent.map (·.toString) |>.getD "."
  let sysInc := if o.nostdinc then [] else (sysroot.map (fun s => [s ++ "/include"])).getD []
  { quoteDirs := dir :: o.quoteDirs, systemDirs := o.systemDirs ++ sysInc,
    quoteOnlyDirs := o.iquoteDirs, userDirs := o.quoteDirs, afterDirs := o.dirAfterDirs,
    defines := o.defines, undefs := o.undefs, undefStd := o.undefStd,
    showIncludes := o.showIncludes, trackDeps := o.depMode != .none,
    assumeMissingHeaders := o.depMissing,
    forceIncludes := o.forceIncludes, dumpDefines := o.dumpDefs,
    dumpIncludes := o.dumpIncludes,
    trigraphs := o.trigraphs || (!o.lang.gnu && (o.lang.std == .c11 || o.lang.std == .c17)),
    opts := langOf o }

def outputFor (o : Options) (input : String) (ext : String) : String :=
  match o.output with
  | some f => f
  | none => ((System.FilePath.mk input).withExtension ext).fileName.getD ("a." ++ ext)

/-- The targets of the `-MT`/`-MQ` options, or the default target (the `-o` file, else the
    input's object name), for the dependency rule (`-M` family). -/
def depTargetsOf (o : Options) (file : String) : List String :=
  match o.depTargets with
  | [] => [match o.output with
           | some f => f
           | none => ((System.FilePath.mk file).withExtension "o").fileName.getD "a.o"]
  | ts => ts.map (fun t => if t.2 then makeEscape t.1 else t.1)

/-- The dependency rule text for one input file (`-M` family). With `-MP`, GCC adds a phony
    target for every dependency *other than the main file*. -/
def depText (o : Options) (file : String) (deps : List String) : String :=
  let rule := depRule (depTargetsOf o file) deps false
  if o.depPhony then
    rule ++ String.intercalate "\n" ((deps.filter (· != file)).map (fun d => d ++ ":")) ++ "\n"
  else rule

/-- The default `.d` file name for `-MD`/`-MMD` without `-MF`: the `-o` file with its
    extension replaced by `.d` (GCC derives it from the output file). -/
def defaultDepFile (o : Options) (file : String) : String :=
  let out := outputFor o file "o"
  if out.endsWith ".o" then out.dropRight 2 ++ ".d" else out ++ ".d"

/-- The base name of the `-save-temps` intermediate files: the `-o` file without its
    extension (GCC names the intermediates after the output file). -/
def saveTempsBase (o : Options) (file : String) : String :=
  let out := outputFor o file "o"
  if out.endsWith ".o" then out.dropRight 2 else out

/-- Render the final macro table as `#define` lines (`-dM`), sorted by name like GCC.
    Dynamic builtins (`__FILE__`, `__LINE__`, `__DATE__`, `__TIME__`) are skipped: they
    expand at use sites, so a `#define` line for them would be empty and misleading. -/
def dumpMacros (st : PP.PPState) : String :=
  let sorted := st.macros.toList.filter (fun p => !p.2.builtin)
    |>.toArray.qsort (fun a b => a.1 < b.1)
  let lines := sorted.toList.map (fun p =>
    let m := p.2
    let params := match m.params with
      | none => ""
      | some ps => "(" ++ String.intercalate ", " (if m.variadic then ps ++ ["..."] else ps) ++ ")"
    s!"#define {p.1}{params}{if m.body.isEmpty then "" else " " ++ PP.renderToks m.body}")
  String.intercalate "\n" lines ++ "\n"

/-! ## `-Wimplicit-fallthrough` comment annotations

GCC's `-Wimplicit-fallthrough=3` (the `-Wextra` level) suppresses the warning when a
fall-through annotation comment immediately precedes the case label — wherever it sits
between the previous statement and the label: at the end of the statement's line, on its
own line, or on the label's line before the label.  The TAST carries no comments, so the
driver re-checks the source: it walks the token stream backward from the diagnostic (the
first statement of the fallen-into case) to the `case`/`default` keyword of the label,
then scans the raw text from that keyword toward the file start over white space and
comments; a crossed comment whose text is a GCC level-3 annotation suppresses the
warning. -/

/-- Does a comment body match a GCC `-Wimplicit-fallthrough=3` fall-through annotation?
    Case-insensitive `fall(s)?[ \t-]*thr(ough|u)?` (also `-fallthrough` / `@fallthrough@`). -/
def ftMatch (body : String) : Bool :=
  let c := body.toLower.foldl (fun acc ch =>
    if ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '-' || ch == '@' then acc
    else acc ++ String.singleton ch) ""
  -- A comment must BE the annotation (`fall(s) thr(ough|u)?`, spacing/dashes
  -- ignored) or one of the exact forms `-fallthrough`, `@fallthrough@`,
  -- `lint -fallthrough`.  A comment that merely CONTAINS the phrase (e.g.
  -- "unannotated fall-through between switch labels") does not count.
  c == "fallthrough" || c == "fallthru" || c == "fallthr"
  || c == "fallsthrough" || c == "fallsthr" || c == "fallsthru"
  || c == "falltbr" || c == "fallstbr" || c == "lintfallthrough"

/-- The raw source as an array of character-array lines (split at `\n`). -/
def ftLines (src : String) : Array (Array Char) :=
  ((src.splitOn "\n").map (fun l => l.data.toArray)).toArray

/-- Skip spaces and tabs in a line (for `#`-directive detection). -/
partial def ftAfterWs (l : Array Char) : Nat → Nat
  | i => if i < l.size && (l[i]! == ' ' || l[i]! == '\t') then ftAfterWs l (i + 1) else i

/-- Does a line start (after optional white space) with a `#line` / `# <number>` line-marker
    directive?  Those rewrite the presumed line numbers, so the raw text can no longer be
    addressed by a token's line; the warning is then kept instead of scanning wrong lines. -/
def ftLineMarker? (l : Array Char) : Bool :=
  match l.findIdx? (fun c => c != ' ' && c != '\t') with
  | none => false
  | some i =>
    if l[i]! != '#' then false
    else
      let j := ftAfterWs l (i + 1)
      if j >= l.size then false
      else if l[j]!.isDigit then true
      else if l[j]! != 'l' then false
      else
        let r := l.extract (j + 4) l.size
        (j + 4 <= l.size && l[j+1]! == 'i' && l[j+2]! == 'n' && l[j+3]! == 'e' &&
          (r.size == 0 || !(r[0]!.isAlphanum || r[0]! == '_')))

/-- First main-file token at or after `loc` (the diagnostic points at the statement's first
    token; macro-expanded tokens share the expansion point's location). -/
partial def ftTokAt (toks : Array Token) (loc : SrcLoc) : Nat → Option Nat
  | i =>
    if i >= toks.size then none
    else
      let t := toks[i]!
      if t.loc.line > loc.line || (t.loc.line == loc.line && t.loc.col >= loc.col) then some i
      else ftTokAt toks loc (i + 1)

/-- Walk the token stream backward from the diagnostic to the `case`/`default` keyword of
    the label fallen into.  Between the diagnostic and the label there are only the label
    itself, goto labels and (possibly empty) compound braces, so the walk stops at the
    first `case`/`default` keyword at bracket depth 0, at a `;` (a statement boundary —
    no label) or at the start of the stream.  An unmatched `{` is the compound that holds
    the statement, not a nested one. -/
partial def ftWalk (toks : Array Token) : Nat → Nat → Option Nat
  | 0, _ => none
  | i + 1, depth =>
    match toks[i]!.kind with
    | .kw .kwCase | .kw .kwDefault => if depth == 0 then some i else ftWalk toks i depth
    | .punct .semi => if depth == 0 then none else ftWalk toks i depth
    | .punct .rbrace => ftWalk toks i (depth + 1)
    | .punct .lbrace => ftWalk toks i (if depth == 0 then 0 else depth - 1)
    | _ => ftWalk toks i depth

/-- Position of the last `//` pair with both slashes before `ci` in `l` (none if absent). -/
private partial def ftLastSlash (l : Array Char) : Nat → Option Nat
  | j =>
    if j < 2 then none
    else if l[j - 1]! == '/' && l[j]! == '/' then some (j - 1)
    else ftLastSlash l (j - 1)

/-- Position of the last `/*` opener with its `/` before `ci` in `l` (none if absent). -/
private partial def ftLastOpen (l : Array Char) : Nat → Option Nat
  | j =>
    if j < 1 then none
    else if l[j - 1]! == '/' && l[j]! == '*' then some (j - 1)
    else ftLastOpen l (j - 1)

/-- The text between (bj, bc) and (li, ci) (exclusive end), lines joined with `\n`. -/
private partial def ftRegion (lines : Array (Array Char)) : Nat → Nat → Nat → Nat → String
  | bj, bc, li, ci =>
    if bj == li then
      if bc <= ci then String.mk ((lines[bj]!.extract bc ci).toList) else ""
    else
      let head := String.mk ((lines[bj]!.extract bc (lines[bj]!.size)).toList)
      let mid := String.intercalate "\n"
        ((List.range (li - bj - 1)).map (fun k => String.mk (lines[bj + 1 + k]!.toList)))
      let tail := String.mk ((lines[li]!.extract 0 ci).toList)
      head ++ "\n" ++ mid ++ "\n" ++ tail

mutual
/-- Scan the text before the case label backward over white space and comments; true when
    a crossed comment is a fall-through annotation.  (`li`, `ci`) is the exclusive end of
    the region: line `li`, char index `ci` within it. -/
private partial def ftScan (lines : Array (Array Char)) : Nat → Nat → Bool
  | li, ci =>
    if ci == 0 then
      if li == 0 then false else ftLineEnd lines (li - 1) lines[li - 1]!.size
    else
      let l := lines[li]!
      let ch := l[ci - 1]!
      if ch == ' ' || ch == '\t' || ch == '\r' || ch == Char.ofNat 11 || ch == Char.ofNat 12 then
        ftScan lines li (ci - 1)
      else if ci >= 2 && l[ci - 2]! == '*' && ch == '/' then
        match ftLastOpen l (ci - 2) with
        | some p =>
          if ftMatch (ftRegion lines li (p + 2) li (ci - 2)) then true
          else ftScan lines li p
        | none => false
      else false

/-- Entering a line through its end (the previous line ended): a `//` comment ends at the
    newline, so first check for the line comment (a `*//*` junction is a block comment
    boundary, not a line comment), then continue with the plain scan. -/
private partial def ftLineEnd (lines : Array (Array Char)) : Nat → Nat → Bool
  | li, ci =>
    if ci >= 2 then
      match ftLastSlash lines[li]! (ci - 1) with
      | some p =>
        let l := lines[li]!
        if p >= 1 && l[p - 1]! == '*' && p + 2 < ci && l[p + 2]! == '*' then
          -- `*//*` junction: the second slash opens a block comment, not a line comment
          let body := ftRegion lines li (p + 3) li (if l[ci - 2]! == '*' && l[ci - 1]! == '/' then ci - 2 else ci)
          if ftMatch body then true else ftScan lines li (p + 1)
        else if ftMatch (ftRegion lines li (p + 2) li ci) then true
        else ftLineEnd lines li p
      | none => ftScan lines li ci
    else ftScan lines li ci
end

/-- True when the source text before the diagnostic (which points at the first statement
    of the fallen-into case) carries a fall-through annotation comment. -/
def fallthroughAnnotated (lines : Array (Array Char)) (toks : Array Token) (loc : SrcLoc) :
    Bool :=
  match ftTokAt toks loc 0 with
  | none => false
  | some j =>
    match ftWalk toks j 0 with
    | none => false
    | some k =>
      let kl := toks[k]!.loc.line
      let kc := toks[k]!.loc.col
      let sp := toks[k]!.spelling.data.toArray
      if sp.isEmpty || kl == 0 || kc == 0 || lines.size < kl then false
      else
        let l := lines[kl - 1]!
        -- The token must really sit at that position in the raw text (guards against
        -- `#line`-shifted or macro-generated positions): keep the warning otherwise.
        kc - 1 + sp.size <= l.size &&
          (List.range sp.size).all (fun i => l[kc - 1 + i]? == some sp[i]!) &&
          (match l[kc - 1 + sp.size]? with
           | some c => !(c.isAlphanum || c == '_')
           | none => true) &&
          ftScan lines (kl - 1) (kc - 1)

/-- Drop the diagnostics for fall-through edges whose case label is preceded by a
    fall-through annotation comment in the main source file (GCC `-Wextra` behavior). -/
def dropAnnotatedFallthrough (mainFile : String) (mainSrc : String) (toks : Array Token)
    (ds : Array Diag) : Array Diag :=
  if !(ds.any (fun d =>
      d.flag == some "implicit-fallthrough" && d.loc.file == mainFile && d.loc.line != 0)) then ds
  else
    let lines := ftLines mainSrc
    if lines.any ftLineMarker? then
      -- `#line`/line-marker directives: raw text is not addressable by token line
      ds
    else
      let mtoks := toks.filter (fun t => t.loc.file == mainFile)
      ds.filter fun d =>
        if d.flag != some "implicit-fallthrough" then true
        else if d.loc.file != mainFile || d.loc.line == 0 then true
        else !(fallthroughAnnotated lines mtoks d.loc)

/-- Phase 2: print diagnostics (GCC style, stderr) after `-fmax-errors`/`-Wfatal-errors`; fail the
    compilation (with an already-printed message) if any of them is an error. -/
def reportDiags (o : Options) (ds : Array Diag) : ExceptT String IO Unit := do
  let ds := (langOf o).warn.truncate ds
  for d in ds do IO.eprintln d.render
  if ds.any (·.isError) then throw ""

/-- Compile one C file. `some (Sum.inl asm)` = generated assembly (link/`-c`/`-S` path),
    `some (Sum.inr text)` = preprocessed source or a dependency rule (`-E`/`-M`/`-MM`),
    `none` = nothing to emit (`-fsyntax-only`, or `-M` with `-MF`). -/
def compileC (o : Options) (sysroot : Option String) (file : String) :
    ExceptT String IO (Option (Sum AsmProgram String)) := do
  let opts := langOf o
  let src ← IO.FS.readFile file
  let (pp, st, ppDiags) ← liftC (← PP.preprocessFull (ppConfig o file sysroot) PP.FileSys.real file src)
  let deps := (if o.depNoSys then st.deps.filter (fun d => !d.2) else st.deps).map (·.1)
  if o.depMode == .rule then
    -- `-M`/`-MM`: the dependency rule is the output (stdout, or the `-MF` file)
    match o.depFile with
    | some f => IO.FS.writeFile f (depText o file deps); return none
    | none => return some (Sum.inr (depText o file deps))
  if o.depMode == .side then
    -- `-MD`/`-MMD`: write the `.d` file while compiling normally
    IO.FS.writeFile (o.depFile.getD (defaultDepFile o file)) (depText o file deps)
  if o.mode == .preprocess then
    reportDiags o ppDiags
    if o.dumpMacros then
      let text := dumpMacros st
      if o.saveTemps then IO.FS.writeFile (saveTempsBase o file ++ ".i") text
      return some (Sum.inr text)
    let text := PP.printTokens pp
    let text :=
      -- `-dD`: command-line `-D` macros are not source `#define` lines, so emit them
      -- explicitly at the top of the output (GCC lists them under "<command-line>").
      if o.dumpDefs then
        (o.defines.map (fun (n, v) => s!"#define {n}{if v.isEmpty then "" else " " ++ v}") ++ [""])
          |> String.intercalate "\n" |> (· ++ text)
      else text
    if o.saveTemps then IO.FS.writeFile (saveTempsBase o file ++ ".i") text
    return some (Sum.inr text)
  if o.saveTemps then
    IO.FS.writeFile (saveTempsBase o file ++ ".i") (PP.printTokens pp)
  let (toks, lexDiags) ← liftC (Lex.convertTokensDiag pp opts)
  let (ast, parseDiags) ← liftC (Parse.parseTranslationUnitDiags toks opts)
  let front := ppDiags ++ lexDiags ++ parseDiags
  -- syntax errors: report them all and stop before Sema (avoids cascades)
  if front.any (·.isError) then reportDiags o front
  let (tu, semaDiags) ← liftC (Sema.analyzeDiags ast opts file)
  let semaDiags := dropAnnotatedFallthrough file src toks semaDiags
  reportDiags o (front ++ semaDiags)
  if o.syntaxOnly then return none
  let ir ← liftC (IR.lowerTUWith tu opts)
  liftC (IR.verifyModule ir)
  let ir := Opt.optimize opts.optLevel ir
  if o.emitIR then IO.eprint ir.render
  let asm ← liftC (CG.codegenWith ir opts)
  return some (Sum.inl asm)

/-- `libNAME.a` in the first directory that has it. -/
def findLib (dirs : List String) (name : String) : IO (Option String) := do
  for d in dirs do
    let p := d ++ "/lib" ++ name ++ ".a"
    if ← fileExists p then return some p
  return none

/-- Read a static archive: every member is a relocatable object. -/
def readArchiveFile (path : String) : ExceptT String IO Link.Archive := do
  let bytes ← IO.FS.readBinFile path
  let mems ← liftC (Link.readArchive bytes)
  let objs ← mems.foldlM (fun acc m => do
    let o ← liftC (Elf.readRel (path ++ "(" ++ m.1 ++ ")") m.2)
    return acc.push o) (#[] : Array Obj.ObjFile)
  return { name := path, members := objs }

def runDriver (o : Options) : ExceptT String IO Unit := do
  -- phase 2: driver-level option warnings (`c23cc: warning: …`) come first, before anything else
  for w in o.warnings do IO.eprintln w
  if o.version then IO.println version; return
  if o.inputs.isEmpty then die "no input files"
  if o.mode != .link && o.inputs.length > 1 && o.output.isSome then
    die "cannot specify -o with -c, -S or -E and multiple source files"
  let sysroot ← defaultSysroot o
  if o.verbose then
    let sr := sysroot.getD "<none>"
    IO.eprintln s!"c23cc: sysroot: {sr}"
  let mut objs : Array Obj.ObjFile := #[]
  let mut archives : Array Link.Archive := #[]
  let asC := o.xLang == some "c"
  let asAsm := o.xLang == some "assembler"
  for f in o.inputs do
    if asC || (!asAsm && f.endsWith ".c") then
      match ← compileC o sysroot f with
      | none => pure ()
      | some (Sum.inr text) =>
        match o.output with
        | some out => IO.FS.writeFile out text
        | none => IO.print text
      | some (Sum.inl asm) =>
        if o.saveTemps then
          IO.FS.writeFile (saveTempsBase o f ++ ".s") (Asm.printAsm asm)
        if o.mode == .assemble then
          IO.FS.writeFile (outputFor o f "s") (Asm.printAsm asm)
        else
          let obj ← liftC (Asm.assemble f asm)
          if o.mode == .compile then
            let bytes ← liftC (Elf.writeRel obj)
            IO.FS.writeBinFile (outputFor o f "o") bytes
          else
            objs := objs.push obj
    else if f.endsWith ".s" then
      if o.mode == .assemble then
        -- -S with an assembly input just copies it through
        IO.FS.writeFile (outputFor o f "s") (← IO.FS.readFile f)
      else
        let obj ← liftC (Asm.assemble f (← liftC (Asm.parseAsm f (← IO.FS.readFile f))))
        if o.mode == .compile then
          IO.FS.writeBinFile (outputFor o f "o") (← liftC (Elf.writeRel obj))
        else objs := objs.push obj
    else if f.endsWith ".o" then
      if o.mode != .link then die s!"linker input file '{f}' unused because linking not done"
      objs := objs.push (← liftC (Elf.readRel f (← IO.FS.readBinFile f)))
    else if f.endsWith ".a" then
      if o.mode != .link then die s!"linker input file '{f}' unused because linking not done"
      archives := archives.push (← readArchiveFile f)
    else
      die s!"unsupported input file '{f}'"
  if o.mode != .link || o.syntaxOnly then return
  -- shared library (task PH2-P3-SHARED): no startup code and no libc — undefined symbols are
  -- allowed (they become dynamic imports) and `-l` options are accepted and ignored
  if o.shared then
    let img ← liftC (Link.linkSharedAll { soname := o.soname } objs archives)
    let bytes ← liftC (Elf.Dyn.writeShared img)
    let out := o.output.getD "a.out"
    IO.FS.writeBinFile out bytes
    IO.setAccessRights out { user := { read := true, write := true, execution := true },
                             group := { read := true, execution := true }, other := { read := true, execution := true } }
    return
  -- static PIE (task PIE-CORE): a directly runnable static ET_DYN image — the kernel maps it at
  -- a random base address and rcrt1.o self-relocates it (`.rela.dyn` R_X86_64_RELATIVE entries
  -- through `_DYNAMIC`) before calling any C code, so no PT_INTERP, no DT_NEEDED, no text
  -- relocations and no writable+executable segment
  if o.pieLink then
    if !o.nostartfiles && !o.nostdlib then
      match sysroot with
      | some sr =>
        let p := sr ++ "/lib/rcrt1.o"
        unless ← fileExists p do
          die "c23cc: error: cannot find rcrt1.o in the sysroot (run scripts/build_libc.py to build the static-PIE startup file)"
        objs := #[← liftC (Elf.readRel p (← IO.FS.readBinFile p))] ++ objs
      | none => die "c23cc: error: -pie needs a sysroot providing lib/rcrt1.o (run scripts/build_libc.py)"
    if !o.nostdlib then
      let libDirs := o.libDirs ++ (sysroot.map (fun sr => sr ++ "/lib/pie")).toList ++ (sysroot.map (· ++ "/lib")).toList
      let libs := if o.libs.contains "c" then o.libs else o.libs ++ ["c"]
      for l in libs do
        match ← findLib libDirs l with
        | some p => archives := archives.push (← readArchiveFile p)
        | none => if o.libs.contains l then die s!"cannot find -l{l}"
    let img ← liftC (Link.linkStaticPieAll {} objs archives)
    let bytes ← liftC (Link.writeStaticPie img)
    let out := o.output.getD "a.out"
    IO.FS.writeBinFile out bytes
    IO.setAccessRights out { user := { read := true, write := true, execution := true },
                             group := { read := true, execution := true }, other := { read := true, execution := true } }
    return
  if !o.nostartfiles && !o.nostdlib then
    let crt := sysroot.map (· ++ "/lib/crt1.o")
    match crt with
    | some p =>
      if ← fileExists p then
        objs := #[← liftC (Elf.readRel p (← IO.FS.readBinFile p))] ++ objs
      else objs := #[← liftC (Asm.assemble "<builtin _start>" builtinStart)] ++ objs
    | none => objs := #[← liftC (Asm.assemble "<builtin _start>" builtinStart)] ++ objs
  if !o.nostdlib then
    let libDirs := o.libDirs ++ (sysroot.map (· ++ "/lib")).toList
    let libs := if o.libs.contains "c" then o.libs else o.libs ++ ["c"]
    for l in libs do
      match ← findLib libDirs l with
      | some p => archives := archives.push (← readArchiveFile p)
      | none =>
        if o.libs.contains l then die s!"cannot find -l{l}"
        -- the implicit default libc is optional (sysroot may not be built yet)
  -- link everything
  let img ← liftC (Link.linkAll {} objs archives)
  let bytes ← liftC (Elf.writeExec img)
  let out := o.output.getD "a.out"
  IO.FS.writeBinFile out bytes
  IO.setAccessRights out { user := { read := true, write := true, execution := true },
                           group := { read := true, execution := true }, other := { read := true, execution := true } }

def main (args : List String) : IO UInt32 := do
  -- GNU Coding Standards §4.9: `--help` prints the usage summary and exits with status 0. It is
  -- an immediate option, handled before `parseArgs`: `parseArgs` rejects every unrecognized
  -- option (the p2-driver unit tests pin that), so recognizing `--help` there would change the
  -- locked contract of the option parser.
  if args.contains "--help" then
    IO.print helpText
    return 0
  match parseArgs args with
  | .error e => IO.eprintln s!"c23cc: error: {e}"; return 1
  | .ok o =>
    match ← (runDriver o).run with
    | .ok () => return 0
    | .error e =>
      -- "" = diagnostics were already printed (phase 2 `reportDiags`)
      unless e.isEmpty do IO.eprintln e
      return 1

end C23.Driver

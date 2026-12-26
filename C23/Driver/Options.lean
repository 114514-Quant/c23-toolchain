/-
  C23.Driver.Options — command-line parsing for `c23cc` (GCC-compatible subset, see docs/DESIGN.md
  §Driver): `-E -S -c -fsyntax-only -o F -I D -isystem D -D N[=V] -U N -nostdinc -nostdlib
  -nostartfiles -static -O0..-O3 -g -w -Wall -Werror -std=… --sysroot=D --emit-ir -v --version`,
  inputs `.c .s .o .a`.

  Phase 2 (docs/PHASE2.md §Dialects/§Diagnostics): `-std=` accepts every spelling in
  `stdSpellings` (default `gnu23`; `c99`/`c89`/`gnu99`/`-ansi` are rejected with an error listing
  the supported values), `-static` and `-pthread` are accepted, and options the toolchain does not
  implement are warned about and never silently ignored: unknown `-Wfoo` produces an
  `[-Wunsupported-option]` warning, unknown `-f…`/`-m…` an "unrecognized command-line option"
  warning, and the dependency-generation options `-M*` are warned about and ignored. `-fPIC`/`-fpic`
  enable position-independent code generation (task PH2-PIC) and `-fno-pic`/`-fno-PIC` disable it.
  `-fPIE`/`-fpie`/`-pie` build a position-independent executable (task PIE-CORE): `-fPIE` selects
  PIE code generation (like `-fPIC`, but assuming every symbol resolves inside the executable),
  `-pie` links a directly runnable static ET_DYN that self-relocates. Like GCC, the last option of
  each family wins: `-fno-pie`/`-fno-PIE` turn the PIE code generation back off (leaving the `-fPIC`
  state alone), `-no-pie` undoes `-pie`, and `-static-pie` is an alias for `-pie -fPIE` (c23cc
  always links statically).
  `-shared` builds a shared library (task PH2-P3-SHARED): no startup code or libc is linked,
  undefined symbols are allowed (they become dynamic imports), and `-Wl,-soname,NAME` sets
  `DT_SONAME`; `-shared -static` is an error. Diagnostics output is handled by `C23.Driver.Main`.

  This file also holds the driver identity shared by `c23cc` and `c23ar` (`--version`/`--help`,
  GNU Coding Standards §4.8/§4.9, task PH2-CLI-GNU): the package name and version, the
  bug-reporting address and the warranty line, plus `versionText`. The constants live here —
  not in `C23.Driver.Main` — because `C23.Link.Ar` (the `c23ar` tool) needs them too and
  `C23.Driver.Main` imports `C23.Link.Ar`, so the reverse import would be a cycle.
-/

import C23.Core.LangOpts

namespace C23.Driver

/-! ### Warning-option semantics (phase 2, task PH3-L1-WARN)

`-Wformat` is a *family* option, as in GCC: `-Wformat` enables the whole family
(`-Wformat`, `-Wformat-extra-args`, `-Wformat-nonliteral`, `-Wformat-security`,
`-Wformat-zero-length`), `-Wno-format` disables all of them, and
`-Werror=format` / `-Wno-error=format` promote / demote all of them.  The last
option on the command line wins for every individual flag, so
`-Wall -Wformat -Wno-format` leaves the family off and
`-Wformat -Wno-format-extra-args` leaves the family on except
`-Wformat-extra-args`. -/

/-- The flags enabled / disabled together by `-Wformat` / `-Wno-format`. -/
def formatFamily : List String :=
  ["format", "format-extra-args", "format-zero-length", "format-overflow", "format-truncation"]

/-- The flags of the family that `arg` (the full `-W` argument, including a
    `no-` / `error=` / `no-error=` prefix) selects: all of them for the family
    spellings (`format`, `no-format`, `error=format`, `no-error=format`), just
    the flag itself otherwise. -/
def familyFlags (arg : String) : List String :=
  let base := if arg.startsWith "no-error=" then arg.drop 9
    else if arg.startsWith "error=" then arg.drop 6
    else if arg.startsWith "no-" then arg.drop 3
    else arg
  if base == "format" then formatFamily else [base]

inductive Mode where
  | preprocess   -- -E
  | assemble     -- -S
  | compile      -- -c
  | link
  deriving Repr, BEq, Inhabited

/-- Dependency generation (`-M` family, task PH3-PPOPTS): `-M`/`-MM` write the rule as the
    output (and imply `-E`); `-MD`/`-MMD` write a `.d` file while compiling normally. -/
inductive DepMode where
  | none
  | rule
  | side
  deriving Repr, BEq, Inhabited

structure Options where
  inputs : List String := []
  output : Option String := none
  mode : Mode := .link
  quoteDirs : List String := []
  systemDirs : List String := []
  defines : List (String × String) := []
  undefs : List String := []
  libDirs : List String := []
  libs : List String := []
  sysroot : Option String := none
  nostdinc : Bool := false
  nostdlib : Bool := false
  nostartfiles : Bool := false
  optLevel : Nat := 0
  emitIR : Bool := false
  /-- -fsyntax-only: stop after semantic analysis (diagnostics only). -/
  syntaxOnly : Bool := false
  verbose : Bool := false
  version : Bool := false
  /-- Phase 2: dialect / warning / debug options for all stages (docs/PHASE2.md). `optLevel` above
      is copied into `lang.optLevel` by the driver. -/
  lang : LangOpts := {}
  /-- Driver-level warnings (`c23cc: warning: …`), in command-line order; the driver prints them
      before compilation starts. They never affect the exit status. -/
  warnings : List String := []
  /-- `-dM` (with `-E`): output every macro defined at the end of preprocessing as `#define`
      lines (including the predefined macros) instead of the translation unit. Implies `-E`. -/
  dumpMacros : Bool := false
  /-- `-dD`: keep `#define` / `#undef` directive lines in the `-E` output. -/
  dumpDefs : Bool := false
  /-- `-dI`: keep `#include` directive lines in the `-E` output. -/
  dumpIncludes : Bool := false
  /-- `-include FILE` / `-imacros FILE`, in command-line order (`true` = `-imacros`: the
      file's macros take effect but its tokens are not part of the output). -/
  forceIncludes : List (String × Bool) := []
  /-- `-iquote DIR`: searched for `#include "..."` only (before the `-I` directories). -/
  iquoteDirs : List String := []
  /-- `-idirafter DIR`: searched for both include forms, after the system directories. -/
  dirAfterDirs : List String := []
  /-- `-undef`: do not predefine the system-specific macros. -/
  undefStd : Bool := false
  /-- `-H`: print the name of every file the preprocessor opens to stderr. -/
  showIncludes : Bool := false
  /-- `-trigraphs`: translate the nine trigraph sequences (they are also translated in the
      ISO dialects that still have them, `-std=c11`/`-std=c17`). -/
  trigraphs : Bool := false
  /-- Dependency generation (`-M` family). -/
  depMode : DepMode := .none
  /-- `-MM` / `-MMD`: mention only user header files, not system header files. -/
  depNoSys : Bool := false
  /-- `-MF FILE` / `-Wp,-MD,FILE`: where to write the dependency file. -/
  depFile : Option String := none
  /-- `-MT TARGET` / `-MQ TARGET` in command-line order (`true` = `-MQ`: escape the name
      for make). Multiple targets may be given (and comma-separated within one option). -/
  depTargets : List (String × Bool) := []
  /-- `-MP`: add a phony target for every header dependency. -/
  depPhony : Bool := false
  /-- `-MG`: treat missing header files as generated files (no error). -/
  depMissing : Bool := false
  /-- `-x LANG`: the language of the following input files (`c`, `none`, `assembler`). -/
  xLang : Option String := none
  /-- `-save-temps`: keep the intermediate `<base>.i` and `<base>.s` files. -/
  saveTemps : Bool := false
  /-- `-shared`: link a shared library (ET_DYN) instead of an executable (task PH2-P3-SHARED). -/
  shared : Bool := false
  /-- `-static`: recorded so `-shared -static` can be rejected. -/
  staticLink : Bool := false
  /-- `-Wl,-soname,NAME` — recorded as `DT_SONAME` in the shared object. -/
  soname : Option String := none
    /-- `-pie`: link a position-independent executable (a directly runnable static ET_DYN,
      task PIE-CORE) instead of a non-PIE static executable; undone by `-no-pie` (the last
      of `-pie`/`-no-pie` wins, as in GCC). -/
  pieLink : Bool := false
  /-- The PIE code-generation option seen on the command line (`-fPIE`/`-fpie`), for the
      "option is not used in this compilation mode" warning with `-fsyntax-only`. `-pie` and
      `-no-pie` are link options and never reported (they are silently ignored in the modes
      that do not link, as in GCC). -/
  pieArg : String := ""
  deriving Repr, Inhabited

/-- `-std=` values (phase 2): dialect and GNU flag. -/
def stdOf? (v : String) : Option (CStd × Bool) :=
  match v with
  | "c11" | "c1x" | "iso9899:2011" => some (.c11, false)
  | "gnu11" | "gnu1x" => some (.c11, true)
  | "c17" | "c18" | "iso9899:2017" | "iso9899:2018" => some (.c17, false)
  | "gnu17" | "gnu18" => some (.c17, true)
  | "c23" | "c2x" | "iso9899:2024" => some (.c23, false)
  | "gnu23" | "gnu2x" => some (.c23, true)
  | _ => none

/-- Every `-std=` spelling the driver accepts (mirrors `stdOf?`; used in error messages). -/
def stdSpellings : List String :=
  ["c11", "c1x", "iso9899:2011", "gnu11", "gnu1x", "c17", "c18", "iso9899:2017", "iso9899:2018",
   "gnu17", "gnu18", "c23", "c2x", "iso9899:2024", "gnu23", "gnu2x"]

/-- Apply one `-W<arg>` option (phase 2).  The last option for a flag wins:
    `-Wfoo` removes `foo` from `disabled`, `-Wno-foo` removes it from `enabled`
    and `asError`, so `-Wall -Wformat -Wno-format` and `-Wno-format -Wformat`
    both end in the GCC state.  `-Wformat` / `-Wno-format` /
    `-Werror=format` / `-Wno-error=format` act on the whole format family. -/
def warnOpt (w : WarnOpts) (arg : String) : WarnOpts :=
  if arg == "all" then { w with wall := true }
  else if arg == "extra" || arg == "" then { w with wextra := true }
  else if arg == "error" then { w with werror := true }
  else if arg == "no-error" then { w with werror := false }
  else if arg == "fatal-errors" then { w with fatalErrors := true }
  else if arg.startsWith "error=" then
    -- the last of -Werror=flag / -Wno-error=flag wins, as in GCC; the flags are
    -- also enabled (removed from `disabled`)
    let flags := familyFlags arg
    { w with asError := w.asError ++ flags,
             notError := w.notError.filter (fun f => !flags.contains f),
             disabled := w.disabled.filter (fun f => !flags.contains f) }
  else if arg.startsWith "no-error=" then
    let flags := familyFlags arg
    { w with notError := w.notError ++ flags,
             asError := w.asError.filter (fun f => !flags.contains f) }
  else if arg.startsWith "no-" then
    let flags := familyFlags arg
    { w with disabled := w.disabled ++ flags,
             enabled := w.enabled.filter (fun f => !flags.contains f),
             asError := w.asError.filter (fun f => !flags.contains f) }
  else
    let flags := familyFlags arg
    { w with enabled := w.enabled ++ flags,
             disabled := w.disabled.filter (fun f => !flags.contains f) }

/-- `-O` levels (phase 2): `-O0` = 0; `-O`, `-O1`, `-Og`, `-Os`, `-Oz` = 1; `-O2`, `-O3`,
    `-Ofast` = 2. Like GCC, any higher numeric level (`-O4`, `-O100`…) is accepted and capped at
    the highest implemented level (REV-FRONT r08). -/
def optLevelOf? (v : String) : Option Nat :=
  if v == "" then some 1
  else if v == "0" then some 0
  else if v == "1" || v == "s" || v == "z" || v == "g" then some 1
  else if v == "2" || v == "3" || v == "fast" then some 2
  else if v.all (·.isDigit) then some 2
  else none

/-- Is `arg` (the text after `-W`) a warning option the driver knows? Unknown ones produce an
    `[-Wunsupported-option]` warning instead of changing the warning state. -/
def isKnownWarnArg (arg : String) : Bool := arg == "trigraphs" ||
  arg == "all" || arg == "" || arg == "error" || arg == "no-error" || arg == "fatal-errors" ||
    arg.startsWith "error=" || arg.startsWith "no-error=" || isKnownWarning arg

/-- `-Wl,`-style pass-through options (`-Wl,`/`-Wa,`/`-Wp,`): there is nothing to pass to. -/
def isPassThroughWarn (arg : String) : Bool :=
  arg.startsWith "l," || arg.startsWith "a," || arg.startsWith "p,"

/-- Dependency-generation options: warned about and ignored (they must not break `make`). -/
def depGenOptions : List String := ["-M", "-MM", "-MD", "-MMD", "-MP", "-MG"]

/-- Record a driver-level warning (`c23cc: warning: …`). -/
def withWarning (o : Options) (msg : String) : Options :=
  { o with warnings := o.warnings ++ [s!"c23cc: warning: {msg}"] }

/-! ### Dependency output (`-M` family, task PH3-PPOPTS)

Pure helpers, shared by the driver and the unit tests. -/

/-- Escape a file name for make (`-MQ`/`-MQ`-style quoting): `$` becomes `$$`, `#` becomes `\#`,
    and a space or tab becomes `\ ` (backslash + the character). -/
def makeEscape (s : String) : String :=
  let esc (c : Char) : List Char :=
    if c == '$' then ['$','$']
    else if c == '#' then ['\\','#']
    else if c == ' ' || c == '\t' then ['\\', c]
    else [c]
  String.mk (s.toList.flatMap esc)

/-- Split a `-MT` argument into targets: GCC splits the argument at whitespace, so
    `-MT 'a b'` names two targets. (`-MQ` does not split: its whole argument is one
    quoted target.) -/
def splitTargets (s : String) (quoted : Bool) : List (String × Bool) :=
  (s.split (fun c => c == ' ' || c == '\t')).filter (· != "") |>.map (·, quoted)

/-- One dependency rule in make syntax: `targets: deps`, wrapped at ~72 columns with ` \`
    continuations (each continuation line starts with one space, as GCC's does), plus a phony
    target `dep:` for every dependency when `phony` (`-MP`). -/
def depRule (targets deps : List String) (phony : Bool) : String := Id.run do
  let mut line := String.intercalate " " targets ++ ":"
  let mut out : List String := []
  for d in deps do
    if line.length + 1 + d.length > 72 then
      out := out ++ [line ++ " \\"]
      line := " " ++ d
    else
      line := line ++ " " ++ d
  out := out ++ [line]
  if phony then
    for d in deps do
      out := out ++ [d ++ ":"]
  (String.intercalate "\n" out) ++ "\n"

/-! ### Driver identity (`--version`, `--help`; GNU Coding Standards §4.8/§4.9)

Shared by `c23cc` (`C23.Driver.Main`) and `c23ar` (`C23.Link.Ar`). The copyright holder and the
license text are deliberately left unset: the repository does not state them yet, so they must not
be invented (ELEC-478). Filling `copyrightLine` / `licenseNotice` is all that is needed once the
owner decides. -/

/-- The package name printed in parentheses in the `--version` first line. -/
def pkgName : String := "lean-c23"

/-- The package version printed after the package name. -/
def pkgVersion : String := "0.1"

/-- The bug-reporting address printed by `--help` and the usage message (pending owner
    confirmation, ELEC-478). -/
def bugReportUrl : String := "https://github.com/114514-Quant/c23-toolchain/issues"

/-- The copyright line of the `--version` output; `none` = not printed yet. -/
def copyrightLine : Option String := none

/-- The license notice of the `--version` output; `none` = not printed yet. -/
def licenseNotice : Option String := none

/-- The warranty disclaimer GNU Coding Standards §4.8 asks for. -/
def noWarrantyLine : String := "There is NO WARRANTY, to the extent permitted by law."

/-- The `--version` output of program `prog` (`c23cc`/`c23ar`), without a trailing newline:
    the first line `prog (pkgName) pkgVersion`, then the copyright and license lines when set,
    then the warranty disclaimer. -/
def versionText (prog : String) : String :=
  String.intercalate "\n"
    ([s!"{prog} ({pkgName}) {pkgVersion}"] ++ copyrightLine.toList ++ licenseNotice.toList ++
      [noWarrantyLine])

partial def parseArgs (args : List String) (o : Options := {}) : Except String Options :=
  match args with
  | [] =>
    -- task PIE-CORE: with `-fsyntax-only` no code is generated, so the PIE code-generation
    -- options are unused; report that like clang's "argument unused during compilation" (a
    -- warning that never affects the exit status). With `-E` the options DO have an effect —
    -- they select the `__PIE__`/`__pie__`/`__PIC__`/`__pic__` predefined macros — so they are
    -- not reported there (GCC is silent in both modes).
    if o.syntaxOnly && o.pieArg != "" then
      .ok { o with warnings := o.warnings ++
        [s!"c23cc: warning: option '{o.pieArg}' is not used in this compilation mode and was ignored"] }
    else .ok o
  | "-E" :: rest => parseArgs rest { o with mode := .preprocess }
  | "-S" :: rest => parseArgs rest { o with mode := .assemble }
  | "-c" :: rest => parseArgs rest { o with mode := .compile }
  | "-o" :: f :: rest => parseArgs rest { o with output := some f }
  | "-I" :: d :: rest => parseArgs rest { o with quoteDirs := o.quoteDirs ++ [d] }
  | "-isystem" :: d :: rest => parseArgs rest { o with systemDirs := o.systemDirs ++ [d] }
  | "-nostdinc" :: rest => parseArgs rest { o with nostdinc := true }
  | "-nostdlib" :: rest => parseArgs rest { o with nostdlib := true, nostartfiles := true }
  | "-nostartfiles" :: rest => parseArgs rest { o with nostartfiles := true }
  | "--emit-ir" :: rest => parseArgs rest { o with emitIR := true }
  | "-fsyntax-only" :: rest => parseArgs rest { o with syntaxOnly := true }
  | "--version" :: rest => parseArgs rest { o with version := true }
  | "-v" :: rest => parseArgs rest { o with verbose := true }
  | a :: rest =>
    if a.startsWith "-I" then parseArgs rest { o with quoteDirs := o.quoteDirs ++ [a.drop 2] }
    else if a.startsWith "-D" then
      let d := a.drop 2
      match d.splitOn "=" with
      | [n] => parseArgs rest { o with defines := o.defines ++ [(n, "1")] }
      | n :: vs => parseArgs rest { o with defines := o.defines ++ [(n, "=".intercalate vs)] }
      | [] => .error "bad -D"
    else if a.startsWith "-U" then parseArgs rest { o with undefs := o.undefs ++ [a.drop 2] }
    else if a.startsWith "-L" then parseArgs rest { o with libDirs := o.libDirs ++ [a.drop 2] }
    else if a.startsWith "-l" then parseArgs rest { o with libs := o.libs ++ [a.drop 2] }
    else if a.startsWith "--sysroot=" then parseArgs rest { o with sysroot := some (a.drop 10) }
    else if a.startsWith "-O" then
      match optLevelOf? (a.drop 2) with
      | some lvl => parseArgs rest { o with optLevel := lvl }
      | none => .error s!"argument to '-O' is not a non-negative integer or a known level ('{a.drop 2}')"
    -- phase 2 (contract; task PH2-DRIVER completes and documents the option handling)
    else if a.startsWith "-std=" then
      match stdOf? (a.drop 5) with
      | some (std, gnu) => parseArgs rest { o with lang := { o.lang with std := std, gnu := gnu } }
      | none => .error ("unsupported -std value '" ++ a.drop 5 ++ "' (supported: " ++
        ", ".intercalate stdSpellings ++ ")")
    else if a == "-pedantic" || a == "-Wpedantic" then
      parseArgs rest { o with lang := { o.lang with warn := { o.lang.warn with pedantic := true } } }
    else if a == "-pedantic-errors" then
      parseArgs rest { o with lang := { o.lang with warn := { o.lang.warn with pedanticErrors := true } } }
    else if a == "-w" then
      parseArgs rest { o with lang := { o.lang with warn := { o.lang.warn with suppressAll := true } } }
    else if a == "-fpermissive" then
      parseArgs rest { o with lang := { o.lang with warn := { o.lang.warn with permissive := true } } }
    else if a.startsWith "-W" then
      let arg := a.drop 2
      if arg.startsWith "l,-soname," || arg.startsWith "l,-soname=" then
        -- `-Wl,-soname,NAME` / `-Wl,-soname=NAME`: recorded as DT_SONAME (task PH2-P3-SHARED)
        parseArgs rest { o with soname := some (arg.drop 10) }
      else if arg.startsWith "p," then
        -- `-Wp,-MD,FILE` / `-Wp,-MMD,FILE`: the preprocessor's own dependency options
        -- (task PH3-PPOPTS). Any other `-Wp,` option falls through to the pass-through
        -- warning below.
        match (arg.drop 2).splitOn "," with
        | [md, f] =>
          if md == "-MD" then
            parseArgs rest { o with depMode := .side, depNoSys := false, depFile := some f }
          else if md == "-MMD" then
            parseArgs rest { o with depMode := .side, depNoSys := true, depFile := some f }
          else parseArgs rest (withWarning o s!"pass-through option '{a}' is not supported and was ignored")
        | _ => parseArgs rest (withWarning o s!"pass-through option '{a}' is not supported and was ignored")
      else if isPassThroughWarn arg then
        parseArgs rest (withWarning o s!"pass-through option '{a}' is not supported and was ignored")
      else if arg.startsWith "no-" then
        -- like GCC, -Wno-<anything> is accepted silently (it only silences)
        parseArgs rest { o with lang := { o.lang with warn := warnOpt o.lang.warn arg } }
      else if isKnownWarnArg arg then
        parseArgs rest { o with lang := { o.lang with warn := warnOpt o.lang.warn arg } }
      else
        parseArgs rest (withWarning o s!"unknown warning option '{a}' [-Wunsupported-option]")
    else if a == "-g0" then parseArgs rest { o with lang := { o.lang with debug := false } }
    else if a.startsWith "-g" then parseArgs rest { o with lang := { o.lang with debug := true } }
    else if a == "-ftls-model=local-exec" || a == "-ftls-model=initial-exec" then
      parseArgs rest { o with lang := { o.lang with tls := true } }
    else if a.startsWith "-ftls-model=" then
      .error s!"unsupported TLS model '{a.drop 12}' (supported: local-exec, initial-exec)"
    else if a.startsWith "-fmax-errors=" then
      match (a.drop 13).toNat? with
      | some n => parseArgs rest { o with lang := { o.lang with warn := { o.lang.warn with maxErrors := n } } }
      | none => .error "argument to '-fmax-errors=' is not a non-negative integer"
    else if a == "-ansi" then
      .error ("unsupported option '-ansi' (C89/C90 dialect; supported -std values: " ++
        ", ".intercalate stdSpellings ++ ")")
    else if a == "-shared" then
      -- shared libraries (task PH2-P3-SHARED): `-shared -static` is an error, like GNU ld
      if o.staticLink then
        .error "cannot mix '-shared' with '-static' (a shared object cannot be statically linked)"
      else if o.pieLink then
        .error "cannot mix '-shared' with '-pie' (a shared object is not an executable)"
      -- `-shared` implies position-independent code (the shared-object linker cannot apply
      -- text relocations, so non-PIC code could not be linked into a shared object anyway)
      else parseArgs rest { o with shared := true, lang := { o.lang with pic := true } }
    else if a == "-static" then
      if o.shared then
        .error "cannot mix '-shared' with '-static' (a shared object cannot be statically linked)"
      else parseArgs rest { o with staticLink := true }
    else if a == "-m32" || a == "-m16" || a == "-mx32" then
      .error s!"unsupported option '{a}' (only the 64-bit x86-64 target is supported)"
    else if a.startsWith "-march=" then
      let t := a.drop 7
      if t == "x86-64" || t == "x86-64-v2" || t == "x86-64-v3" || t == "x86-64-v4" then
        parseArgs rest o
      else .error s!"unsupported target '{t}' for '-march=' (only x86-64 is supported)"
    else if a == "-static" || a == "-pthread" || a == "-m64" then
      parseArgs rest o
    else if a == "-fPIC" || a == "-fpic" then
      -- position-independent code (task PH2-P3-PIC): GOT/PLT-based access to preemptible
      -- symbols, suitable for `ld.lld -shared` (zero text relocations).  Like GCC, a
      -- supported -fPIC/-fpic produces no diagnostic.
      parseArgs rest { o with lang := { o.lang with pic := true } }
    else if a == "-fno-pic" || a == "-fno-PIC" then
      parseArgs rest { o with lang := { o.lang with pic := false } }
    else if a == "-fPIE" || a == "-fpie" then
      -- position-independent executable code generation (task PIE-CORE): like -fPIC, but
      -- assuming every symbol resolves inside the final executable.  Like GCC, a supported
      -- -fPIE/-fpie produces no diagnostic; with -fsyntax-only no code is generated, so the
      -- option is reported as unused there (see the base case of `parseArgs`).
      parseArgs rest { o with pieArg := a, lang := { o.lang with pic := true, pie := true } }
    else if a == "-pie" then
      if o.shared then
        .error "cannot mix '-shared' with '-pie' (a shared object is not an executable)"
      else
        -- like GCC, -pie implies -fPIE for the compilations of the same invocation
        parseArgs rest { o with pieLink := true, lang := { o.lang with pic := true, pie := true } }
    else if a == "-fno-pie" || a == "-fno-PIE" then
      -- like GCC: accepted silently, and the last of -fPIE/-fpie/-fno-pie/-fno-PIE wins.
      -- -fno-pie clears the PIE code generation (and the __PIE__/__pie__ macros) but leaves
      -- the -fPIC state alone, so after `-fPIE -fno-pie` the __PIC__ macros stay defined.
      parseArgs rest { o with pieArg := "", lang := { o.lang with pie := false } }
    else if a == "-no-pie" then
      -- like GCC: link a non-PIE executable; the last of -pie/-no-pie wins.  Silently
      -- ignored in the modes that do not link.
      parseArgs rest { o with pieLink := false }
    else if a == "-static-pie" then
      -- like GCC: a static PIE.  c23cc always links statically, so this is exactly -pie -fPIE.
      if o.shared then
        .error "cannot mix '-shared' with '-static-pie' (a shared object is not an executable)"
      else
        parseArgs rest { o with pieLink := true, lang := { o.lang with pic := true, pie := true } }
    else if a == "-M" || a == "-MM" then
      -- dependency generation (task PH3-PPOPTS): the rule is the output, like -E
      parseArgs rest { o with depMode := .rule, depNoSys := a == "-MM", mode := .preprocess }
    else if a == "-MF" then
      match rest with
      | f :: r => parseArgs r { o with depFile := some f }
      | [] => .error "missing argument to '-MF'"
    else if a.startsWith "-MF" then
      parseArgs rest { o with depFile := some (a.drop 3) }
    else if a == "-MT" then
      match rest with
      | t :: r => parseArgs r { o with depTargets := o.depTargets ++ splitTargets t false }
      | [] => .error s!"missing argument to '{a}'"
    else if a.startsWith "-MT" then
      parseArgs rest { o with depTargets := o.depTargets ++ splitTargets (a.drop 3) false }
    else if a == "-MQ" then
      -- like GCC, the whole -MQ argument is ONE target, quoted for make (spaces, `$` and
      -- `#` escaped by `makeEscape` when the rule is printed); it is not split at white space
      match rest with
      | t :: r => parseArgs r { o with depTargets := o.depTargets ++ [(t, true)] }
      | [] => .error "missing argument to '-MQ'"
    else if a.startsWith "-MQ" then
      parseArgs rest { o with depTargets := o.depTargets ++ [(a.drop 3, true)] }
    else if a == "-MD" || a == "-MMD" then
      -- -MD / -MMD: write the .d file while compiling, like GCC (no driver warning: the
      -- option is genuinely implemented, and a warning would break `-Werror -MMD`)
      parseArgs rest { o with depMode := .side, depNoSys := a == "-MMD" }
    else if a == "-MP" then
      parseArgs rest { o with depPhony := true }
    else if a == "-MG" then
      parseArgs rest { o with depMissing := true }
    else if a == "-dM" || a == "-dD" || a == "-dI" then
      -- macro dumps (task PH3-PPOPTS): `-dM` implies -E
      if a == "-dM" then parseArgs rest { o with dumpMacros := true, mode := .preprocess }
      else if a == "-dD" then parseArgs rest { o with dumpDefs := true }
      else parseArgs rest { o with dumpDefs := true, dumpIncludes := true }
    else if a == "-P" || a == "-pipe" then
      parseArgs rest o  -- accepted, no-op
    else if a == "-H" then
      parseArgs rest { o with showIncludes := true }
    else if a == "-undef" then
      parseArgs rest { o with undefStd := true }
    else if a == "-trigraphs" then
      parseArgs rest { o with trigraphs := true }
    else if a == "-save-temps" then
      parseArgs rest { o with saveTemps := true }
    else if a == "-iquote" then
      match rest with
      | d :: r => parseArgs r { o with iquoteDirs := o.iquoteDirs ++ [d] }
      | [] => .error "missing argument to '-iquote'"
    else if a == "-idirafter" then
      match rest with
      | d :: r => parseArgs r { o with dirAfterDirs := o.dirAfterDirs ++ [d] }
      | [] => .error "missing argument to '-idirafter'"
    else if a == "-include" then
      match rest with
      | f :: r => parseArgs r { o with forceIncludes := o.forceIncludes ++ [(f, false)] }
      | [] => .error "missing argument to '-include'"
    else if a == "-imacros" then
      match rest with
      | f :: r => parseArgs r { o with forceIncludes := o.forceIncludes ++ [(f, true)] }
      | [] => .error "missing argument to '-imacros'"
    else if a == "-x" then
      -- `-x LANG`: the language of the following input files (task PH3-PPOPTS)
      match rest with
      | lang :: r =>
        if lang == "c" || lang == "none" || lang == "assembler" then
          parseArgs r { o with xLang := some lang }
        else .error s!"language '{lang}' not recognized (supported: c, none, assembler)"
      | [] => .error "missing argument to '-x'"
    else if a.startsWith "-x" then
      let lang := a.drop 2
      if lang == "c" || lang == "none" || lang == "assembler" then
        parseArgs rest { o with xLang := some lang }
      else .error s!"language '{lang}' not recognized (supported: c, none, assembler)"
    else if a.startsWith "-f" || a.startsWith "-m" then
      parseArgs rest { o with warnings := o.warnings ++
        [s!"c23cc: warning: unrecognized command-line option '{a}'"] }
    else if a.startsWith "-" then .error s!"unknown option '{a}'"
    else parseArgs rest { o with inputs := o.inputs ++ [a] }

end C23.Driver

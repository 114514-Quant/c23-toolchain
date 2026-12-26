/-
  Tests.Unit.P2.DRIVER — unit tests of task PH2-DRIVER (group "p2-driver", phase 2 / ELEC-500):
  command-line parsing into Options/LangOpts (-std spellings, -W*, -pedantic, -g, -O*, ignored-
  option warnings, dependency-generation options).
  Case names must start with the prefix "p2-driver:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P2.DRIVER
open C23 C23.Test

/-- `f` holds on the options parsed from `args`. -/
def okP (f : C23.Driver.Options → Bool) (args : List String) : Bool :=
  match C23.Driver.parseArgs args with
  | .ok o => f o
  | .error _ => false

def isErr (args : List String) : Bool :=
  match C23.Driver.parseArgs args with
  | .error _ => true
  | .ok _ => false

/-- The error message for `args` ("" when parsing succeeds). -/
def errMsg (args : List String) : String :=
  match C23.Driver.parseArgs args with
  | .error e => e
  | .ok _ => ""

/-- `check` for a plain `Bool`. -/
def checkB (name : String) (b : Bool) (msg : String := "condition is false") : Case :=
  check name (fun _ => b) msg

/-- Substring test. -/
def hasSub (needle : String) (hay : String) : Bool := (hay.splitOn needle).length > 1

/-- The driver-level warnings for `args` (empty when parsing fails). -/
def warnsOf (args : List String) : List String :=
  match C23.Driver.parseArgs args with
  | .ok o => o.warnings
  | .error _ => []

def stdIs (s : CStd) (gnu : Bool) (args : List String) : Bool :=
  okP (fun o => o.lang.std == s && o.lang.gnu == gnu) args

def cases : List Case := [
  -- -std= spellings (docs/PHASE2.md §2)
  checkB "p2-driver: stdOf? c23" (C23.Driver.stdOf? "c23" == some (.c23, false)) "expected (.c23, false)",
  checkB "p2-driver: stdOf? gnu23" (C23.Driver.stdOf? "gnu23" == some (.c23, true)) "expected (.c23, true)",
  checkB "p2-driver: stdOf? c2x alias" (C23.Driver.stdOf? "c2x" == some (.c23, false)) "expected (.c23, false)",
  checkB "p2-driver: stdOf? gnu2x alias" (C23.Driver.stdOf? "gnu2x" == some (.c23, true)) "expected (.c23, true)",
  checkB "p2-driver: stdOf? iso9899:2024" (C23.Driver.stdOf? "iso9899:2024" == some (.c23, false)) "expected (.c23, false)",
  checkB "p2-driver: stdOf? c17 spellings" (C23.Driver.stdOf? "c17" == some (.c17, false) && C23.Driver.stdOf? "c18" == some (.c17, false) &&
    C23.Driver.stdOf? "iso9899:2017" == some (.c17, false) && C23.Driver.stdOf? "iso9899:2018" == some (.c17, false)) "expected (.c17, false) for all",
  checkB "p2-driver: stdOf? gnu17/gnu18" (C23.Driver.stdOf? "gnu17" == some (.c17, true) && C23.Driver.stdOf? "gnu18" == some (.c17, true)) "expected (.c17, true)",
  checkB "p2-driver: stdOf? c11 spellings" (C23.Driver.stdOf? "c11" == some (.c11, false) && C23.Driver.stdOf? "c1x" == some (.c11, false) &&
    C23.Driver.stdOf? "iso9899:2011" == some (.c11, false)) "expected (.c11, false)",
  checkB "p2-driver: stdOf? gnu11" (C23.Driver.stdOf? "gnu11" == some (.c11, true)) "expected (.c11, true)",
  checkB "p2-driver: stdOf? rejects c89/c99/gnu99" (C23.Driver.stdOf? "c89" == none && C23.Driver.stdOf? "c99" == none &&
    C23.Driver.stdOf? "gnu99" == none && C23.Driver.stdOf? "iso9899:1990" == none && C23.Driver.stdOf? "" == none) "expected none",
  checkB "p2-driver: -std=c23" (stdIs .c23 false ["-std=c23"]) "expected std c23, strict",
  checkB "p2-driver: -std=gnu23" (stdIs .c23 true ["-std=gnu23"]) "expected std c23, gnu",
  checkB "p2-driver: -std=c2x alias" (stdIs .c23 false ["-std=c2x"]) "expected std c23, strict",
  checkB "p2-driver: -std=c11" (stdIs .c11 false ["-std=c11"]) "expected std c11, strict",
  checkB "p2-driver: -std=iso9899:2017" (stdIs .c17 false ["-std=iso9899:2017"]) "expected std c17, strict",
  checkB "p2-driver: -std=c99 is an error" (isErr ["-std=c99"]) "expected error for -std=c99",
  checkB "p2-driver: -std=c89 is an error" (isErr ["-std=c89"]) "expected error for -std=c89",
  checkB "p2-driver: -std=gnu99 is an error" (isErr ["-std=gnu99"]) "expected error for -std=gnu99",
  checkB "p2-driver: -std= error lists supported values" (hasSub "c23" (errMsg ["-std=c99"]) &&
    hasSub "gnu23" (errMsg ["-std=c99"]) && hasSub "c11" (errMsg ["-std=c99"]) && hasSub "c17" (errMsg ["-std=c99"]))
    "error must list the supported -std values",
  checkB "p2-driver: default dialect is gnu23" (okP (fun o => o.lang.std == .c23 && o.lang.gnu) []) "expected default gnu23",
  checkB "p2-driver: -ansi is an error" (isErr ["-ansi"]) "expected error for -ansi",
  checkB "p2-driver: -ansi error lists supported values" (hasSub "c23" (errMsg ["-ansi"])) "-ansi error must list supported -std values",
  -- -W handling
  checkB "p2-driver: -Wall" (okP (·.lang.warn.wall) ["-Wall"]) "expected wall",
  checkB "p2-driver: -Wextra" (okP (·.lang.warn.wextra) ["-Wextra"]) "expected wextra",
  checkB "p2-driver: -W (bare) is -Wextra" (okP (·.lang.warn.wextra) ["-W"]) "expected wextra",
  checkB "p2-driver: -Werror" (okP (·.lang.warn.werror) ["-Werror"]) "expected werror",
  checkB "p2-driver: -Wno-error clears -Werror" (okP (fun o => !o.lang.warn.werror) ["-Werror", "-Wno-error"]) "expected werror off",
  checkB "p2-driver: -Werror=pedantic" (okP (·.lang.warn.asError.contains "pedantic") ["-Werror=pedantic"]) "expected asError pedantic",
  checkB "p2-driver: -Wno-error=pedantic wins last" (okP (fun o => !o.lang.warn.asError.contains "pedantic" && o.lang.warn.notError.contains "pedantic")
    ["-Werror=pedantic", "-Wno-error=pedantic"]) "expected notError pedantic",
  checkB "p2-driver: -Wno-pedantic disables" (okP (·.lang.warn.disabled.contains "pedantic") ["-Wno-pedantic"]) "expected disabled pedantic",
  checkB "p2-driver: -Wpedantic / -pedantic" (okP (·.lang.warn.pedantic) ["-Wpedantic"] && okP (·.lang.warn.pedantic) ["-pedantic"]) "expected pedantic",
  checkB "p2-driver: -pedantic-errors" (okP (·.lang.warn.pedanticErrors) ["-pedantic-errors"]) "expected pedanticErrors",
  checkB "p2-driver: -w suppresses" (okP (·.lang.warn.suppressAll) ["-w"]) "expected suppressAll",
  checkB "p2-driver: -Wfatal-errors" (okP (·.lang.warn.fatalErrors) ["-Wfatal-errors"]) "expected fatalErrors",
  checkB "p2-driver: -fmax-errors=5" (okP (·.lang.warn.maxErrors == 5) ["-fmax-errors=5"]) "expected maxErrors 5",
  checkB "p2-driver: -fpermissive" (okP (·.lang.warn.permissive) ["-fpermissive"]) "expected permissive",
  -- ignored-option warnings
  checkB "warn: unknown -Wfoo warns" ((warnsOf ["-Wfoo"]).length == 1 && (warnsOf ["-Wfoo"]).any (hasSub "-Wfoo") &&
    (warnsOf ["-Wfoo"]).any (hasSub "unsupported-option")) "expected [-Wunsupported-option] warning",
  checkB "warn: unknown -Wfoo does not change the warning state" ((match C23.Driver.parseArgs ["-Wfoo"] with
     | .ok o => o.lang.warn.enabled.isEmpty && !o.lang.warn.wall
     | .error _ => false)) "expected unchanged warn state",
  checkB "warn: -Wno-foo is accepted silently" ((warnsOf ["-Wno-foo"]).isEmpty && okP (·.lang.warn.disabled.contains "foo") ["-Wno-foo"]) "expected silent -Wno-foo",
  checkB "warn: -Wl, pass-through warns" ((warnsOf ["-Wl,-z"]).length == 1 && (warnsOf ["-Wl,-z"]).any (hasSub "-Wl,-z")) "expected pass-through warning",
  checkB "warn: -Wa, and -Wp, pass-through warn" ((warnsOf ["-Wa,--32"]).length == 1 && (warnsOf ["-Wp,-DFOO"]).length == 1) "expected pass-through warnings",
  checkB "warn: unknown -f option warns" ((warnsOf ["-ffast-math"]).length == 1 && (warnsOf ["-ffast-math"]).any (hasSub "-ffast-math")) "expected unrecognized-option warning",
  checkB "warn: unknown -m option warns" ((warnsOf ["-msse2"]).length == 1 && (warnsOf ["-msse2"]).any (hasSub "-msse2")) "expected unrecognized-option warning",
  checkB "warn: warnings keep command-line order" (let ws := warnsOf ["-Wfoo", "-fbar", "-mbaz"]
    ws.length == 3 && ws.any (hasSub "-Wfoo") && ws.any (hasSub "-fbar") && ws.any (hasSub "-mbaz")) "expected 3 warnings in order",
    checkB "warn: -fPIC/-fpic/-fno-pic are supported and silent" (["-fPIC", "-fpic", "-fno-pic"].all (fun a =>
      (warnsOf [a]).length == 0)) "expected no warning (PIC is implemented, FIX-P2-MAN50)",
  checkB "ok: -fPIE/-fpie/-pie are supported and silent" (["-fPIE", "-fpie", "-pie"].all (fun a =>
      (warnsOf [a]).length == 0)) "expected no warning (PIE is implemented, task PIE-CORE)",
  checkB "ok: -fno-pie/-fno-PIE are supported and silent" (["-fno-pie", "-fno-PIE"].all (fun a =>
      (warnsOf [a]).length == 0 && okP (fun o => !o.lang.pie) [a])) "expected no warning and pie off",
  checkB "ok: -fPIE -fno-pie: the last option wins" (!okP (fun o => o.lang.pie) ["-fPIE", "-fno-pie"] &&
    okP (fun o => o.lang.pie) ["-fno-pie", "-fPIE"]) "expected last-one-wins",
  checkB "ok: -no-pie clears -pie" (okP (·.pieLink) ["-pie"] && !okP (fun o => o.pieLink) ["-pie", "-no-pie"] &&
    okP (·.pieLink) ["-pie", "-no-pie", "-pie"]) "expected the last of -pie/-no-pie to win",
  checkB "ok: -static-pie is an alias for -pie -fPIE" (okP (fun o => o.pieLink && o.lang.pie && o.lang.pic) ["-static-pie"])
    "expected pieLink and PIE code generation",
  checkB "ok: -MD/-MMD write the .d file without a warning" (let ws := warnsOf ["-MD"]
    ws.isEmpty && (warnsOf ["-MMD"]).isEmpty) "expected no -MD/-MMD warning (FIX-P2-MAN71)",
  checkB "ok: -M/-MM/-MP/-MG are implemented and silent" (["-M", "-MM", "-MP", "-MG"].all (fun a =>
      (warnsOf [a]).length == 0)) "expected no warning",
  checkB "ok: -MF consumes its argument" (okP (·.inputs == ["a.c"]) ["-MF", "x.d", "a.c"] && (warnsOf ["-MF", "x.d"]).isEmpty) "expected a.c as input",
  checkB "ok: -MF attached form" (okP (·.inputs == ["a.c"]) ["-MFx.d", "a.c"]) "expected a.c as input",
  checkB "ok: -MT consumes its argument" (okP (·.inputs == ["a.c"]) ["-MT", "x", "a.c"]) "expected a.c as input",
  checkB "ok: -MQ consumes its argument" (okP (·.inputs == ["a.c"]) ["-MQ", "x", "a.c"]) "expected a.c as input",
  -- accepted options
  checkB "ok: -static is accepted" (!isErr ["-static"] && (warnsOf ["-static"]).isEmpty) "expected accepted",
  checkB "ok: -pthread is accepted" (!isErr ["-pthread"] && (warnsOf ["-pthread"]).isEmpty) "expected accepted",
  checkB "ok: -m64 is accepted" (!isErr ["-m64"] && (warnsOf ["-m64"]).isEmpty) "expected accepted",
  checkB "ok: -march=x86-64 is accepted" (!isErr ["-march=x86-64"]) "expected accepted",
  checkB "ok: -march=x86-64-v3 is accepted" (!isErr ["-march=x86-64-v3"]) "expected accepted",
  checkB "err: -m32 is an error" (isErr ["-m32"]) "expected error for -m32",
  checkB "err: -mx32 is an error" (isErr ["-mx32"]) "expected error for -mx32",
  checkB "ok: -shared is accepted" (!isErr ["-shared"] && (warnsOf ["-shared"]).isEmpty) "expected accepted",
  checkB "err: -shared -static is an error" (isErr ["-shared", "-static"] && isErr ["-static", "-shared"]) "expected error for -shared -static",
  checkB "err: -march=i386 is an error" (isErr ["-march=i386"]) "expected error for -march=i386",
  checkB "err: -Zfoo is an error" (isErr ["-Zfoo"]) "expected error for -Zfoo",
  checkB "err: --help is an error" (isErr ["--help"]) "expected error for --help",
  -- levels
  checkB "opt: -O0/-O1/-O2/-O3" (okP (·.optLevel == 0) ["-O0"] && okP (·.optLevel == 1) ["-O1"] &&
    okP (·.optLevel == 2) ["-O2"] && okP (·.optLevel == 2) ["-O3"]) "expected 0/1/2/2",
  checkB "opt: -O/-Os/-Oz/-Og/-Ofast" (okP (·.optLevel == 1) ["-O"] && okP (·.optLevel == 1) ["-Os"] &&
    okP (·.optLevel == 1) ["-Oz"] && okP (·.optLevel == 1) ["-Og"] &&
    okP (·.optLevel == 2) ["-Ofast"]) "expected 1/1/1/1/2",
  checkB "opt: -Ofoo is an error" (isErr ["-Ofoo"]) "expected error for -Ofoo",
  checkB "opt: -O sets lang.optLevel" (okP (fun o => (C23.Driver.langOf o).optLevel == 2) ["-O2"]) "expected langOf optLevel 2",
  checkB "dbg: -g / -g0" (okP (·.lang.debug) ["-g"] && okP (fun o => !o.lang.debug) ["-g0"]) "expected debug on/off",
  checkB "misc: -v / --version" (okP (·.verbose) ["-v"] && okP (·.version) ["--version"]) "expected flags set"
]

def group : Group := { name := "p2-driver", cases := cases }

end Tests.Unit.P2.DRIVER

/-
  C23.PP.Types — LOCKED shared contract of the preprocessor tasks (Leader-owned).
-/
import C23.Core.Token
import C23.Core.LangOpts
import Std.Data.HashMap

namespace C23.PP

/-- Preprocessor configuration from the driver. -/
structure PPConfig where
  /-- `-I` directories (searched for `#include "..."` after the including file's directory). -/
  quoteDirs : List String := []
  /-- `-isystem` and sysroot include directories (searched for both forms, after `quoteDirs`). -/
  systemDirs : List String := []
  /-- `-iquote` directories: searched for `#include "..."` before `quoteDirs`, never for `<...>`. -/
  quoteOnlyDirs : List String := []
  /-- `-I` directories of the driver (searched for both include forms, after `quoteOnlyDirs`
      and `quoteDirs`). The driver fills this; `quoteDirs` stays the unit-test-facing list. -/
  userDirs : List String := []
  /-- `-idirafter` directories: searched for both include forms, after `systemDirs`. -/
  afterDirs : List String := []
  /-- `-D name[=value]` in command-line order (value defaults to "1"). -/
  defines : List (String × String) := []
  /-- `-U name` -/
  undefs : List String := []
  /-- Values for `__DATE__` / `__TIME__` (driver passes fixed values for reproducible tests). -/
  date : String := "\"Jan  1 2025\""
  time : String := "\"00:00:00\""
  /-- Phase 2: dialect and diagnostic options (`__STDC_VERSION__`, C23-only diagnostics, warnings). -/
  opts : LangOpts := {}
  /-- `-undef`: do not predefine the system- and target-specific macros; keep only the
      `__STDC`-prefixed standard macros (`__STDC__`, `__STDC_VERSION__`, `__STDC_HOSTED__`, …). -/
  undefStd : Bool := false
  /-- `-H`: report every file the preprocessor opens (`path` with one dot per include level). -/
  showIncludes : Bool := false
  /-- `-M`-family dependency recording: every file opened is recorded as a dependency
      (with its system-header classification, for `-MM`/`-MMD`). -/
  trackDeps : Bool := false
  /-- `-MG`: a header that cannot be found is recorded as a (generated) dependency instead
      of being an error. -/
  assumeMissingHeaders : Bool := false
  /-- `-include FILE` / `-imacros FILE`, in command-line order (`true` = `-imacros`: the
      file's macros take effect but its tokens are not part of the output). -/
  forceIncludes : List (String × Bool) := []
  /-- `-trigraphs` (or an ISO dialect that still processes them): translate the nine
      trigraph sequences (translation phase 1). -/
  trigraphs : Bool := false
  /-- `-dD`: keep `#define` and `#undef` directive lines in the `-E` output. -/
  dumpDefines : Bool := false
  /-- `-dI`: keep `#include` directive lines in the `-E` output. -/
  dumpIncludes : Bool := false
  deriving Repr, Inhabited

/-- File system access used by `#include`, `#embed`, `__has_include`, `__has_embed`. -/
structure FileSys where
  readText : String → IO (Option String)
  readBinary : String → IO (Option ByteArray)

def FileSys.real : FileSys where
  readText p := do
    try return some (← IO.FS.readFile p) catch _ => return none
  readBinary p := do
    try return some (← IO.FS.readBinFile p) catch _ => return none

/-- In-memory file system for unit tests. -/
def FileSys.ofList (files : List (String × String)) : FileSys where
  readText p := return files.lookup p
  readBinary p := return (files.lookup p).map String.toUTF8

/-- A macro definition. `params = none` for object-like macros. For function-like macros,
    `variadic` means the last parameter is `...` (`__VA_ARGS__`), not included in `params`. -/
structure MacroDef where
  name : String
  params : Option (List String) := none
  variadic : Bool := false
  body : Array PPToken := #[]
  /-- Dynamic builtin macro (`__FILE__`, `__LINE__`, `__DATE__`, `__TIME__`). -/
  builtin : Bool := false
  loc : SrcLoc := {}
  deriving Repr, Inhabited

abbrev MacroTable := Std.HashMap String MacroDef

/-- Environment passed to macro expansion. -/
structure MacroEnv where
  macros : MacroTable
  cfg : PPConfig := {}
  /-- When expanding a `#if`/`#elif` line: `defined X` / `defined(X)` must be left for the evaluator
      (the directive code replaces them before expansion; expansion must not expand the operand). -/
  inIfDirective : Bool := false

/-- Standard predefined macros (§6.10.10) and target macros. Values are token spellings.
    `__FILE__`/`__LINE__`/`__DATE__`/`__TIME__` are dynamic builtins handled by expansion. -/
def predefinedMacros : List (String × String) := [
  ("__STDC__", "1"), ("__STDC_VERSION__", "202311L"), ("__STDC_HOSTED__", "1"),
  ("__STDC_UTF_16__", "1"), ("__STDC_UTF_32__", "1"),
  ("__STDC_LIB_EXT1__", "201112L"),  -- Annex K provided (PH3-ANNEXK-STR/IO, FIX-P2-MAN61)
  ("__STDC_EMBED_NOT_FOUND__", "0"), ("__STDC_EMBED_FOUND__", "1"), ("__STDC_EMBED_EMPTY__", "2"),
  ("__x86_64__", "1"), ("__x86_64", "1"), ("__linux__", "1"), ("__linux", "1"), ("__unix__", "1"),
  ("__LP64__", "1"), ("_LP64", "1"), ("__ELF__", "1"), ("__CHAR_BIT__", "8"),
  ("__SIZEOF_INT__", "4"), ("__SIZEOF_LONG__", "8"), ("__SIZEOF_LONG_LONG__", "8"),
  ("__SIZEOF_SHORT__", "2"), ("__SIZEOF_POINTER__", "8"), ("__SIZEOF_FLOAT__", "4"),
  ("__SIZEOF_DOUBLE__", "8"), ("__SIZEOF_LONG_DOUBLE__", "16"), ("__SIZEOF_SIZE_T__", "8"),
  ("__SIZEOF_WCHAR_T__", "4"), ("__SIZEOF_PTRDIFF_T__", "8"),
  ("__ORDER_LITTLE_ENDIAN__", "1234"), ("__BYTE_ORDER__", "1234"),
  ("__c23cc__", "1")
]

/-- Phase 2: predefined macros for the selected dialect (docs/PHASE2.md §Dialects). Starts from
    `predefinedMacros` (the C23 table) and adjusts `__STDC_VERSION__`; adds `__STRICT_ANSI__` in the
    strict ISO modes, `__OPTIMIZE__` above `-O0`, `__NO_INLINE__` at `-O0`, `__PIC__`/`__pic__` and
    `__PIE__`/`__pie__` for `-fPIC`/`-fPIE`. The preprocessor must initialise its macro table from
    this function (`cfg.opts`), never from `predefinedMacros` directly. -/
def predefinedMacrosFor (o : LangOpts) : List (String × String) :=
  let base := predefinedMacros.map (fun (n, v) =>
    if n == "__STDC_VERSION__" then (n, toString o.stdcVersion ++ "L") else (n, v))
  base ++
    (if o.strict then [("__STRICT_ANSI__", "1")] else []) ++
    (if o.optLevel > 0 then [("__OPTIMIZE__", "1")] else [("__NO_INLINE__", "1")]) ++
    (if o.pic then [("__PIC__", "2"), ("__pic__", "2")] else []) ++
    (if o.pie then [("__PIE__", "2"), ("__pie__", "2")] else []) ++
    [("__ATOMIC_RELAXED", "0"), ("__ATOMIC_CONSUME", "1"), ("__ATOMIC_ACQUIRE", "2"),
     ("__ATOMIC_RELEASE", "3"), ("__ATOMIC_ACQ_REL", "4"), ("__ATOMIC_SEQ_CST", "5")]

end C23.PP

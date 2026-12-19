/-
  Tests.Unit.PPDir — unit test group "ppdir": whole-file preprocessing with an in-memory file
  system (directives, conditionals, includes). Case names start with `ppdir:`.
  OWNER: see tasks_manifest.json (Wave 1 writes the vectors; W2-PPDIR must match them).

  Constraint from the task: `ppdir:` cases may only use object-like macros and `#ifdef`-family
  conditionals (no `#if` expression evaluation, no function-like macros — cases that need those
  are named `ppdir+:` and are checked at integration time).

  Conventions pinned here (Wave 2 must match):
  * `#include "h.h"` from `./main.c` resolves against the including file's directory (`.`),
    then `quoteDirs` (`.`), then `systemDirs` (`/sys`); `#include <h.h>` searches `systemDirs`.
  * `#embed` is replaced by the embedded bytes as decimal integer constants, comma-separated
    (`1,2,3`); an empty file expands to nothing.
  * Any error diagnostic (missing include, `#error`, include depth limit, …) yields `ERROR`.
-/
import C23.Test.Unit
import C23.PP.Directive
import C23.PP.Print

namespace Tests.Unit.PPDir
open C23 C23.Test

/-- Preprocess `main.c` = `src` with extra in-memory files; result = `-E` output with blank lines
    removed and each line trimmed, joined by `|` (`ERROR` on any diagnostic). -/
def pp (files : List (String × String)) (src : String) : IO String := do
  let r ← PP.preprocess { quoteDirs := ["."], systemDirs := ["/sys"] } (PP.FileSys.ofList (("./main.c", src) :: files)) "./main.c" src
  match r with
  | .ok ts => return "|".intercalate (((PP.printTokens ts).splitOn "\n").map String.trim |>.filter (· != ""))
  | .error _ => return "ERROR"

def ppCase (name : String) (files : List (String × String)) (src expected : String) : Case :=
  checkIO name (do
    let got ← pp files src
    return if got == expected then none else some s!"expected «{expected}»\n  got «{got}»")

/-- The same content reachable under both `./h` and `h` (the exact lookup spelling is not pinned). -/
def hdr (h content : String) : List (String × String) := [("./" ++ h, content), (h, content)]

def cases : List Case := [
  -- plain text
  ppCase "ppdir: seed no directives" [] "int a;\nint b;\n" "int a;|int b;",
  ppCase "ppdir: empty file" [] "" "",
  ppCase "ppdir: comments only" [] "// c\n/* b */\n" "",
  -- #define / #undef (object-like only)
  ppCase "ppdir: define and use" [] "#define A 1\nint x = A;\n" "int x = 1;",
  ppCase "ppdir: undef" [] "#define A 1\n#undef A\nA\n" "A",
  ppCase "ppdir: undef undefined" [] "#undef A\nx\n" "x",
  ppCase "ppdir: redefine" [] "#define A 1\n#define A 1\nA\n" "1",
  ppCase "ppdir: define empty" [] "#define E\na E b\n" "a b",
  ppCase "ppdir: macro in macro body" [] "#define A 1\n#define B A+2\nB\n" "1 +2",
  ppCase "ppdir: three uses" [] "#define A 1\nA\nA\nA\n" "1|1|1",
  ppCase "ppdir: not inside string" [] "#define N 42\nchar *s = \"N\";\n" "char *s = \"N\";",
  ppCase "ppdir: define value 0 still defined" [] "#define A 0\n#ifdef A\nyes\n#endif\n" "yes",
  ppCase "ppdir: spaced directive" [] "#  define A 1\nA\n" "1",
  ppCase "ppdir: two defines two lines" [] "#define A 1\nA\n#define B 2\nB\n" "1|2",
  -- conditionals (#ifdef family only)
  ppCase "ppdir: ifdef defined" [] "#define A\n#ifdef A\nyes\n#endif\n" "yes",
  ppCase "ppdir: ifdef undefined" [] "#ifdef A\nyes\n#endif\n" "",
  ppCase "ppdir: ifdef else" [] "#ifdef A\nyes\n#else\nno\n#endif\n" "no",
  ppCase "ppdir: ifndef undefined" [] "#ifndef A\nyes\n#endif\n" "yes",
  ppCase "ppdir: ifndef defined" [] "#define A 1\n#ifndef A\nyes\n#endif\n" "",
  ppCase "ppdir: nested ifdef" [] "#define B 1\n#ifdef A\nx\n#ifdef B\ny\n#endif\n#else\nz\n#endif\n" "z",
  ppCase "ppdir: nested in else" [] "#define B 1\n#ifdef A\nx\n#else\n#ifdef B\nw\n#endif\n#endif\n" "w",
  ppCase "ppdir: error in skipped branch" [] "#ifdef A\n#error oops\n#endif\nok\n" "ok",
  ppCase "ppdir: undef in conditional" [] "#define A\n#ifdef A\n#undef A\n#endif\n#ifdef A\nyes\n#else\nno\n#endif\n" "no",
  ppCase "ppdir: define in skipped branch" [] "#ifdef X\n#define Y 1\n#endif\n#ifdef Y\nyes\n#else\nno\n#endif\n" "no",
  ppCase "ppdir: use inside conditional" [] "#define A 1\n#ifdef A\nA\n#endif\n" "1",
  ppCase "ppdir: define inside conditional" [] "#define A 1\n#ifdef A\n#define B 2\n#endif\nA B\n" "1 2",
  ppCase "ppdir: elifdef taken" [] "#define B\n#ifdef A\nx\n#elifdef B\ny\n#endif\n" "y",
  ppCase "ppdir: elifndef false" [] "#define B\n#ifdef A\nx\n#elifndef B\ny\n#else\nz\n#endif\n" "z",
  ppCase "ppdir: elifndef true" [] "#ifdef A\nx\n#elifndef B\ny\n#else\nz\n#endif\n" "y",
  -- #include and guards
  ppCase "ppdir: quote include" (hdr "h.h" "hi\n") "#include \"h.h\"\n" "hi",
  ppCase "ppdir: angle include" [("s.h", "sys\n"), ("/sys/s.h", "sys\n")] "#include <s.h>\n" "sys",
  ppCase "ppdir: nested include" ((hdr "a.h" "#include \"b.h\"\na\n") ++ (hdr "b.h" "b\n")) "#include \"a.h\"\n" "b|a",
  ppCase "ppdir: macros carry into include" (hdr "h.h" "G\n") "#define G 7\n#include \"h.h\"\n" "7",
  ppCase "ppdir: macros carry out of include" (hdr "h.h" "#define K 9\n") "#include \"h.h\"\nK\n" "9",
  ppCase "ppdir: include guard" (hdr "h.h" "#ifndef H\n#define H\nbody\n#endif\n") "#include \"h.h\"\n#include \"h.h\"\n" "body",
  ppCase "ppdir: pragma once" (hdr "h.h" "#pragma once\nonce\n") "#include \"h.h\"\n#include \"h.h\"\n" "once",
  ppCase "ppdir: guard visible after include" (hdr "h.h" "#ifndef H\n#define H\n#endif\n") "#include \"h.h\"\n#ifdef H\nyes\n#endif\n" "yes",
  ppCase "ppdir: include in skipped branch" (hdr "h.h" "x\n") "#ifdef A\n#include \"h.h\"\n#endif\n" "",
  ppCase "ppdir: subdirectory include" (hdr "sub/h.h" "deep\n") "#include \"sub/h.h\"\n" "deep",
  ppCase "ppdir: include via macro" (hdr "h.h" "q\n") "#define H \"h.h\"\n#include H\n" "q",
  -- #line, #error, #warning, null directive, non-directive #
  ppCase "ppdir: null directive" [] "#\nint a;\n" "int a;",
  ppCase "ppdir: non-bol # is not a directive" [] "int a; #define B 2\nB\n" "int a; # define B 2|B",
  ppCase "ppdir: __LINE__ after #line" [] "#line 200\n__LINE__\n" "200",
  ppCase "ppdir: __FILE__ after #line" [] "#line 10 \"f.c\"\n__FILE__\n" "\"f.c\"",
  ppCase "ppdir: __FILE__ default" [] "__FILE__\n" "\"./main.c\"",
  ppCase "ppdir: error stops" [] "#error something bad\nx\n" "ERROR",
  ppCase "ppdir: warning continues" [] "#warning wmsg\nx\n" "x",
  -- #embed
  ppCase "ppdir: embed bytes" [("b.bin", "\u0001\u0002\u0003")] "#embed \"b.bin\"\n" "1,2,3",
  ppCase "ppdir: embed empty" [("e.bin", "")] "#embed \"e.bin\"\n" ""
]

def group : Group := { name := "ppdir", cases := cases }

end Tests.Unit.PPDir

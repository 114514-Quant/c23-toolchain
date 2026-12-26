/-
  Tests.Unit.Impl.W2_PPDIR — implementer-owned unit tests of task W2-PPDIR (group "impl-w2-ppdir").
  Focused tests of the directive driver in C23/PP/Directive.lean: include resolution order,
  include-depth limit, #pragma once scoping, #line handling, #embed parameters, error paths.
  Every case must pass.
-/
import C23
import C23.Test.Unit
import C23.PP.Directive
import C23.PP.Print

namespace Tests.Unit.Impl.W2_PPDIR
open C23 C23.Test

/-- Preprocess `main` = `src` with extra in-memory files; result = `-E` output with blank
    lines removed and each line trimmed, joined by `|` (`ERROR` on any diagnostic). -/
def pp (files : List (String × String)) (src : String) : IO String := do
  let r ← PP.preprocess { quoteDirs := ["."], systemDirs := ["/sys"] }
    (PP.FileSys.ofList (("./main.c", src) :: files)) "./main.c" src
  match r with
  | .ok ts => return "|".intercalate (((PP.printTokens ts).splitOn "\n").map String.trim |>.filter (· != ""))
  | .error _ => return "ERROR"

def ppCase (name : String) (files : List (String × String)) (src expected : String) : Case :=
  checkIO name (do
    let got ← pp files src
    return if got == expected then none else some s!"expected «{expected}»\n  got «{got}»")

/-- Like `pp`, but also returns the collected diagnostic messages (`ERROR` on a fatal error). -/
def ppD (files : List (String × String)) (src : String) : IO (String × List String) := do
  let r ← PP.preprocessDiags { quoteDirs := ["."], systemDirs := ["."] }
    (PP.FileSys.ofList (("./main.c", src) :: files)) "./main.c" src
  match r with
  | .ok (ts, ds) =>
    return ("|".intercalate (((PP.printTokens ts).splitOn "\n").map String.trim |>.filter (· != "")),
      ds.map (·.msg) |>.toList)
  | .error _ => return ("ERROR", [])

def ppCaseD (name : String) (files : List (String × String)) (src expected : String)
    (msgs : List String) : Case :=
  checkIO name (do
    let (got, ds) ← ppD files src
    return if got == expected && msgs == ds then none
      else some s!"expected «{expected}» diags {msgs}\n  got «{got}» diags {ds}")

/-- Like `ppD`, but preprocesses with a pre-C23 dialect (`-std=c11 -pedantic`). -/
def ppD11 (files : List (String × String)) (src : String) : IO (String × List String) := do
  let r ← PP.preprocessDiags
    { quoteDirs := ["."], systemDirs := ["."], opts := { std := .c11, warn := { pedantic := true } } }
    (PP.FileSys.ofList (("./main.c", src) :: files)) "./main.c" src
  match r with
  | .ok (ts, ds) =>
    return ("|".intercalate (((PP.printTokens ts).splitOn "\n").map String.trim |>.filter (· != "")),
      ds.map (·.msg) |>.toList)
  | .error _ => return ("ERROR", [])

def ppCaseD11 (name : String) (files : List (String × String)) (src expected : String)
    (msgs : List String) : Case :=
  checkIO name (do
    let (got, ds) ← ppD11 files src
    return if got == expected && msgs == ds then none
      else some s!"expected «{expected}» diags {msgs}\n  got «{got}» diags {ds}")

/-- Content reachable under both `./h` and `h` (the lookup spelling is not pinned). -/
def hdr (h content : String) : List (String × String) := [("./" ++ h, content), (h, content)]

def cases : List Case := [
  -- include resolution: the includer's own directory wins over the quote dirs
  ppCase "impl-ppdir: includer dir wins"
    ((hdr "sub/a.h" "#include \"b.h\"\n") ++ (hdr "sub/b.h" "fromsub\n") ++ (hdr "b.h" "fromroot\n"))
    "#include \"sub/a.h\"\n" "fromsub",
  -- include resolution: a self-including header is diagnosed, not looped forever
  ppCase "impl-ppdir: include depth limit" (hdr "m.h" "#include \"m.h\"\n")
    "#include \"m.h\"\n" "ERROR",
  -- #pragma once is per file: two once-headers each appear exactly once
  ppCase "impl-ppdir: pragma once is per file"
    ((hdr "p.h" "#pragma once\np\n") ++ (hdr "q.h" "#pragma once\nq\n"))
    "#include \"p.h\"\n#include \"q.h\"\n#include \"p.h\"\n#include \"q.h\"\n" "p|q",
  -- #line: the directive sets the line number reported to the NEXT line
  ppCase "line chains" [] "#line 10\n#line 20\n__LINE__\n" "20",
  ppCase "linemarker form" [] "# 7\n__LINE__\n" "7",
  ppCase "line sets file" [] "#line 5 \"f.c\"\n__FILE__\n" "\"f.c\"",
  ppCase "line file persists" [] "#line 1 \"a.c\"\n#line 2\n__FILE__\n" "\"a.c\"",
  -- #embed parameters
  ppCase "embed limit" [("b.bin", "\u0001\u0002\u0003\u0004")] "#embed \"b.bin\" limit(2)\n" "1,2",
  ppCase "embed prefix suffix" [("b.bin", "\u0001\u0002\u0003")]
    "#embed \"b.bin\" limit(2) prefix(0x) suffix(,)\n" "0x 1,2,",
  ppCase "embed if_empty empty" [("e.bin", "")] "#embed \"e.bin\" if_empty(0)\n" "0",
  ppCase "embed if_empty ignored" [("b.bin", "\u0001")] "#embed \"b.bin\" if_empty(9)\n" "1",
  -- error paths
  ppCase "unknown directive" [] "#garbage 1\n" "ERROR",
  ppCaseD "error in taken else" [] "#ifdef A\nx\n#else\n#error bad\nmore\n#endif\n" "more" ["bad"],
  ppCase "unterminated conditional" [] "#ifdef A\nx\n" "ERROR",
  ppCase "warning continues" [] "#warning w\nx\n" "x",
  -- text and pragma handling
  ppCase "pragma operator removed" [] "int x; _Pragma(\"pack(1)\") int y;\n" "int x; int y;",
  ppCase "pragma once is per file"
    ((hdr "p.h" "#pragma once\np\n") ++ (hdr "q.h" "#pragma once\nq\n"))
    "#include \"p.h\"\n#include \"q.h\"\n#include \"p.h\"\n#include \"q.h\"\n" "p|q",
  ppCase "nested guard" ((hdr "g.h" "#ifndef G\n#define G\n#include \"g2.h\"\n#endif\n") ++ (hdr "g2.h" "deep\n"))
    "#include \"g.h\"\n#include \"g.h\"\n" "deep",
  -- __has_attribute / __has_builtin: GNU queries over the compiler's attribute/builtin tables
  ppCase "has attribute known" [] "#if __has_attribute(noreturn)\nyes\n#else\nno\n#endif\n" "yes",
  ppCase "has attribute unknown" [] "#if __has_attribute(not_an_attr)\nyes\n#else\nno\n#endif\n" "no",
  ppCase "has builtin known" [] "#if __has_builtin(__builtin_expect)\nyes\n#else\nno\n#endif\n" "yes",
  ppCase "has builtin family" [] "#if __has_builtin(__atomic_load_n)\nyes\n#else\nno\n#endif\n" "yes",
  ppCase "has builtin unknown" [] "#if __has_builtin(__nosuchbuiltin)\nyes\n#else\nno\n#endif\n" "no",
  -- GCC predefines the query macros, so `defined __has_include` is true (evalIfLine order)
  ppCase "defined has_include" [] "#if defined __has_include\nyes\n#endif\n" "yes",
  -- stringize: a spliced continuation line separates tokens like a space
  ppCase "stringize spliced ws" [] "#define S(x) #x\nS(a\nb)\n" "\"a b\"",
  -- embed: C23 6.10.4.3-4 inserts no commas between prefix, data and suffix; the separating
  -- commas are written in the parameters (the standard's own example style)
  ppCase "embed commas manual" [("b.bin", "\u0041\u0042\u0043")]
    "#embed \"b.bin\" prefix(0,1,) suffix(,2,3)\n" "0,1,65,66,67,2,3",
  ppCase "embed manual commas" [("b.bin", "AB")]
    "#embed \"b.bin\" prefix(0xEF,0xBB,0xCC,) suffix(,)\n" "0xEF,0xBB,0xCC,65,66,",
  -- pedantic diagnostics for C23 constructs in a pre-C23 dialect (accepted as GNU extensions)
  ppCaseD11 "pedantic has_c_attribute" [] "#if __has_c_attribute(nodiscard)\n1\n#endif\n" "1"
    ["'__has_c_attribute' before C23 is a GCC extension"],
  ppCaseD11 "pedantic elifdef" [] "#ifdef A\nx\n#elifndef A\ny\n#endif\n" "y"
    ["'#elifndef' before C23 is a GCC extension"],
  ppCaseD11 "pedantic warning" [] "#warning w\nx\n" "x"
    ["#warning w", "'#warning' before C23 is a GCC extension"],
  ppCaseD "no pedantic in C23" [] "#if __has_c_attribute(nodiscard)\n1\n#endif\n" "1" []
]

def group : Group := { name := "impl-w2-ppdir", cases := cases }

end Tests.Unit.Impl.W2_PPDIR

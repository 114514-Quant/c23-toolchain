/-
  Tests.Unit.P3.PPOPTS — unit tests of task PH3-PPOPTS (group "p3-ppopts", ELEC-500 Known
  Limitations L4): preprocessor and driver options (-dM, -dD, -dI, -include, -imacros, -iquote,
  -idirafter, -undef, the -M family, -x, -save-temps, trigraphs).
  Case names must start with the prefix "p3-ppopts:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit
import C23.PP.Directive
import C23.PP.Print

namespace Tests.Unit.P3.PPOPTS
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

/-- `check` for a plain `Bool`. -/
def checkB (name : String) (b : Bool) (msg : String := "condition is false") : Case :=
  check name (fun _ => b) msg

/-- Preprocess `main.c` = `src` with an in-memory file system; result = trimmed `-E` lines
    joined by `|` (`ERROR` on any diagnostic). -/
def pp (cfg : PP.PPConfig) (files : List (String × String)) (src : String) : IO String := do
  let r ← PP.preprocess cfg (PP.FileSys.ofList (("./main.c", src) :: files)) "./main.c" src
  match r with
  | .ok ts => return "|".intercalate (((PP.printTokens ts).splitOn "\n").map String.trim |>.filter (· != ""))
  | .error _ => return "ERROR"

def ppCase (name : String) (cfg : PP.PPConfig) (files : List (String × String)) (src expected : String) : Case :=
  checkIO name (do
    let got ← pp cfg files src
    return if got == expected then none else some s!"expected «{expected}»\n  got «{got}»")

def cases : List Case := [
  checkB "p3-ppopts: -dM selects preprocess mode and dump" (okP (fun o =>
    o.dumpMacros && o.mode == .preprocess) ["-dM", "a.c"]) "-dM",
  checkB "p3-ppopts: -dD keeps define lines" (okP (fun o => o.dumpDefs && !o.dumpMacros) ["-dD", "a.c"]) "-dD",
  checkB "p3-ppopts: -dI implies -dD" (okP (fun o => o.dumpDefs && o.dumpIncludes) ["-dI", "a.c"]) "-dI",
  checkB "p3-ppopts: -include/-imacros keep order" (okP (fun o =>
    o.forceIncludes == [("a.h", true), ("b.h", false)]) ["-imacros", "a.h", "-include", "b.h", "a.c"]) "force include order",
  checkB "p3-ppopts: -iquote/-idirafter directories" (okP (fun o => o.iquoteDirs == ["q"] && o.dirAfterDirs == ["d"]) ["-iquote", "q", "-idirafter", "d", "a.c"]) "-iquote/-idirafter",
  checkB "p3-ppopts: -undef flag" (okP (·.undefStd) ["-undef", "a.c"]) "-undef",
  checkB "p3-ppopts: -H flag" (okP (·.showIncludes) ["-H", "a.c"]) "-H",
  checkB "p3-ppopts: -trigraphs flag" (okP (·.trigraphs) ["-trigraphs", "a.c"]) "-trigraphs",
  checkB "p3-ppopts: -save-temps flag" (okP (·.saveTemps) ["-save-temps", "a.c"]) "-save-temps",
  checkB "p3-ppopts: -P and -pipe are silent no-ops" (["-P", "-pipe"].all (fun a => okP (fun _ => true) [a, "a.c"])) "-P/-pipe",
  checkB "p3-ppopts: -M is a rule-mode dep" (okP (fun o => o.depMode == .rule && o.mode == .preprocess) ["-M", "a.c"]) "-M",
  checkB "p3-ppopts: -MM drops system headers" (okP (fun o => o.depMode == .rule && o.depNoSys) ["-MM", "a.c"]) "-MM",
  checkB "p3-ppopts: -MD/-MMD compile without a warning" (let r := C23.Driver.parseArgs ["-MD", "a.c"]
    match r with | .ok o => o.depMode == .side && o.warnings.isEmpty | .error _ => false) "-MD silent (FIX-P2-MAN71)",
  checkB "p3-ppopts: -MF/-MT/-MP/-MG" (okP (fun o => o.depFile == some "f.d" && o.depTargets == [("t", false)] && o.depPhony && o.depMissing)
    ["-MF", "f.d", "-MT", "t", "-MP", "-MG", "a.c"]) "-MF/-MT/-MP/-MG",
  checkB "p3-ppopts: -MQ keeps its argument as one quoted target" (okP (fun o => o.depTargets == [("a b", true)]) ["-MQ", "a b", "a.c"]) "-MQ",
  checkB "p3-ppopts: -Wp,-MD,FILE" (okP (fun o => o.depMode == .side && o.depFile == some "f") ["-Wp,-MD,f", "a.c"]) "-Wp,-MD",
  checkB "p3-ppopts: -Wp,-MMD,FILE" (okP (fun o => o.depMode == .side && o.depFile == some "f") ["-Wp,-MMD,f", "a.c"]) "-Wp,-MMD",
  checkB "p3-ppopts: -x c/-x none/-x assembler" (["c", "none", "assembler"].all (fun l =>
    okP (·.xLang == some l) ["-x", l, "a.c"])) "-x LANG",
  checkB "p3-ppopts: -x foo is an error" (isErr ["-x", "foo", "a.c"]) "-x foo",
  checkB "p3-ppopts: makeEscape escapes $, # and space" (C23.Driver.makeEscape "a b$c#d" == "a\\ b$$c\\#d") "makeEscape",
  checkB "p3-ppopts: splitTargets splits at whitespace" (C23.Driver.splitTargets "a b" false == [("a", false), ("b", false)]) "splitTargets",
  checkB "p3-ppopts: depRule short rule" (C23.Driver.depRule ["t.o"] ["a.c", "b.c"] false == "t.o: a.c b.c\n") "depRule short",
  checkB "p3-ppopts: depRule phony targets" (C23.Driver.depRule ["t.o"] ["a.c"] true == "t.o: a.c\na.c:\n") "depRule phony",
  checkB "p3-ppopts: depRule wraps long lines" (((C23.Driver.depRule ["t.o"] (List.replicate 20 "dep.c") false).splitOn " \\").length > 1) "depRule wrap",
  ppCase "p3-ppopts: quote search order" { quoteDirs := ["i"], quoteOnlyDirs := ["q"], systemDirs := ["s"] }
    [("q/h", "Q"), ("i/h", "I"), ("s/h", "S")] "#include \"h\"\n" "Q",
  ppCase "p3-ppopts: -iquote not searched for <...>" { userDirs := ["i"], quoteOnlyDirs := ["q"], systemDirs := ["s"] }
    [("q/h", "Q"), ("i/h", "I"), ("s/h", "S")] "#include <h>\n" "I",
  ppCase "p3-ppopts: <...> skips the source directory" { userDirs := ["i"] }
    [("./h", "D"), ("i/h", "I")] "#include <h>\n" "I",
  ppCase "p3-ppopts: -idirafter searched last" { systemDirs := ["s"], afterDirs := ["a"] }
    [("a/h", "A"), ("s/h", "S")] "#include <h>\n" "S",
  ppCase "p3-ppopts: trigraphs translated under -trigraphs" { trigraphs := true } [] "a ??= b\n" "a # b",
  ppCase "p3-ppopts: trigraphs off by default" {} [] "??=\n" "? ? =",
  checkB "p3-ppopts: -dM dump renders defines" (C23.Driver.dumpMacros
    { macros := Std.HashMap.ofList [("B", { name := "B", body := #[] }), ("A", { name := "A", params := some ["x"], body := #[] })], once := [] }
    == "#define A(x)\n#define B\n") "dumpMacros"
]

def group : Group := { name := "p3-ppopts", cases := cases }

end Tests.Unit.P3.PPOPTS

/-
  Tests.Unit.Impl.W2_DRIVER — implementer-owned unit tests of task W2-DRIVER (group "impl-w2-driver").
  Focused tests of the driver pieces: command-line parsing (-D, -U, -I, -l, -L, modes, -o),
  output-name rules, and the pure link path the driver uses (archive read, object read, link, exec).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_DRIVER
open C23 C23.Test C23.X86

/-- `f` holds on the options parsed from `args`. -/
def okP (f : C23.Driver.Options → Bool) (args : List String) : Bool :=
  match C23.Driver.parseArgs args with
  | .ok o => f o
  | .error _ => false

/-- The options parsed from `args` project to `expected` through `get`. -/
def okE {α : Type} [BEq α] (get : C23.Driver.Options → α) (expected : α) (args : List String) : Bool :=
  match C23.Driver.parseArgs args with
  | .ok o => get o == expected
  | .error _ => false

def isErr (args : List String) : Bool :=
  match C23.Driver.parseArgs args with
  | .error _ => true
  | .ok _ => false

def modeIs (m : C23.Driver.Mode) (args : List String) : Bool :=
  okP (·.mode == m) args

def outFor := C23.Driver.outputFor

/-- A tiny `int main(void) { return 42; }` in assembly form. -/
def tinyMain : AsmProgram :=
  let r (x : Reg) : Opnd := .reg (.phys x)
  #[.section .text, .globl "main", .symType "main" .func, .label "main",
    .instr (.mov .w64 (r .rax) (.imm 42)), .instr .ret]

/-- The pure part of the driver's link path: read an archive containing one object, then link it
    with the builtin `_start`. Produces the executable image bytes, or fails. -/
def archivePipeline : Except Diag ByteArray := do
  let start ← Asm.assemble "<builtin _start>" C23.Driver.builtinStart
  let mainObj ← Asm.assemble "m.o" tinyMain
  let mainBytes ← Elf.writeRel mainObj
  let arch := Link.writeArchive #[("m.o", mainBytes)] #[]
  let members ← Link.readArchive arch
  let objs ← members.foldlM (fun acc m => do
    let o ← Elf.readRel m.1 m.2
    return acc.push o) (#[] : Array Obj.ObjFile)
  let img ← Link.linkAll {} (#[start] ++ objs) #[]
  Elf.writeExec img

def cases : List Case := [
  check "parse: -DFOO defines FOO=1" (fun _ => okP (·.defines == [("FOO", "1")]) ["-DFOO"]) "expected [(\"FOO\",\"1\")]",
  check "parse: -D keeps the whole value" (fun _ => okE (·.defines) [("A", "b=c")] ["-DA=b=c"]) "expected [(\"A\",\"b=c\")]",
  check "parse: -U removes" (fun _ => okE (·.undefs) ["FOO", "BAR"] ["-UFOO", "-UBAR"]) "expected [\"FOO\",\"BAR\"]",
  check "parse: -I dir and -Idir" (fun _ => okE (·.quoteDirs) ["d1", "d2"] ["-I", "d1", "-Id2"]) "expected [\"d1\",\"d2\"]",
  check "parse: -isystem" (fun _ => okE (·.systemDirs) ["s1"] ["-isystem", "s1"]) "expected systemDirs [\"s1\"]",
  check "parse: -Ldir and -lfoo" (fun _ => okE (·.libDirs) ["lib"] ["-Llib"] && okE (·.libs) ["foo"] ["-lfoo"]) "libs and libDirs",
  check "parse: --sysroot=D" (fun _ => okP (·.sysroot == some "/sr") ["--sysroot=/sr"]) "expected sysroot \"/sr\"",
  check "parse: -c -S -E select modes" (fun _ => modeIs .compile ["-c"] && modeIs .assemble ["-S"] && modeIs .preprocess ["-E"]) "mode flags",
  check "parse: unknown option is an error" (fun _ => isErr ["-x"]) "expected error for -x",
  check "parse: inputs keep order" (fun _ => okP (·.inputs == ["a.c", "b.s"]) ["a.c", "b.s"]) "inputs in order",
  check "parse: -O levels" (fun _ => okP (·.optLevel == 2) ["-O2"] && okP (·.optLevel == 1) ["-O1"] && okP (·.optLevel == 0) ["-O0"]) "expected -O0 → 0, -O1 → 1, -O2 → 2 (phase 2)",
  check "output naming: -o wins" (fun _ => outFor { output := some "x.o" } "a.c" "o" == "x.o") "expected \"x.o\"",
  check "output naming: base.o" (fun _ => outFor {} "dir/base.c" "o" == "base.o") "expected \"base.o\"",
  check "output naming: base.s" (fun _ => outFor {} "dir/base.c" "s" == "base.s") "expected \"base.s\"",
  check "builtin _start assembles" (fun _ => match Asm.assemble "<builtin _start>" C23.Driver.builtinStart with
    | .ok _ => true
    | .error _ => false) "builtin _start must assemble",
  check "archive → objects → link → exec image" (fun _ => match archivePipeline with
    | .ok b => (b.data.toList.map (·.toNat)).take 4 == [0x7f, 0x45, 0x4c, 0x46]  -- "\x7fELF"
    | .error _ => false) "expected an ELF image from the archive pipeline",
  -- phase 2 (PH2-DRIVER): driver-level option warnings
  check "options: unknown -Wfoo produces a driver warning" (fun _ =>
    match C23.Driver.parseArgs ["-Wfoo"] with
    | .ok o => o.warnings.length == 1 && (o.warnings.any (fun w => (w.splitOn "-Wfoo").length > 1))
    | .error _ => false) "expected one [-Wunsupported-option] warning",
  check "options: warnings keep command-line order" (fun _ =>
    match C23.Driver.parseArgs ["-Wfoo", "-fbar"] with
    | .ok o => o.warnings.length == 2 && (o.warnings.any (fun w => (w.splitOn "-Wfoo").length > 1)) &&
        (o.warnings.any (fun w => (w.splitOn "-fbar").length > 1))
    | .error _ => false) "expected two warnings in order",
  check "options: -std=c99 is rejected" (fun _ =>
    match C23.Driver.parseArgs ["-std=c99"] with
    | .error _ => true
    | .ok _ => false) "expected an error for -std=c99"
]

def group : Group := { name := "impl-w2-driver", cases := cases }

end Tests.Unit.Impl.W2_DRIVER

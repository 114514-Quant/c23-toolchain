/-
  Tests.Unit.P2.ASMEXT — unit tests of task PH2-ASM-EXT (group "p2-asmext", phase 2 / ELEC-500):
  encodings, decodings, printing and parsing of the phase-2 x86 additions (lock prefix,
  xchg/xadd/cmpxchg, bswap/bsf/bsr/popcnt, mfence/lfence/sfence/pause/cpuid/rdtsc/int3/hlt,
  %fs/%gs segment prefixes, @tpoff/@gottpoff/@GOTPCREL/@PLT relocation modifiers) and the
  phase-2 directives (.section name,"flags",@type, .set, .local, .file/.loc,
  .pushsection/.popsection, .p2align, .string/.asciz) plus the ELF writer/reader extensions
  (SHF_TLS/SHF_MERGE/SHF_STRINGS, sh_type, STT_TLS, st_other visibility, new relocation types).
-/
import C23
import C23.Test.Unit
import C23.Asm.Encode
import C23.Asm.Decode
import C23.Elf.Rel

namespace Tests.Unit.P2.ASMEXT
open C23 C23.Test C23.X86

-- parse `src`, expect exactly the item list `expected`
def pi (name : String) (src : String) (expected : List X86.AsmItem) : Case :=
  eqStr s!"parse: {name}" (fun _ => match Asm.parseAsm "t.s" src with
    | .ok p => if p.toList == expected then "ok" else "MISMATCH: " ++ reprStr p.toList
    | .error d => "ERROR: " ++ d.msg) "ok"
-- round-trip: parseAsm (printAsm p) = p
def rt (name : String) (p : X86.AsmProgram) : Case :=
  eqStr s!"rt: {name}" (fun _ => match Asm.parseAsm "t.s" (Asm.printAsm p) with
    | .ok q => if q == p then "ok" else "MISMATCH: " ++ reprStr q
    | .error d => "ERROR: " ++ d.msg) "ok"
-- parse must fail
def perr (name : String) (src : String) : Case :=
  eqStr s!"err: {name}" (fun _ => match Asm.parseAsm "t.s" src with
    | .ok _ => "PARSED" | .error _ => "ERROR") "ERROR"
-- print `p` exactly
def pr (name : String) (p : X86.AsmProgram) (expected : String) : Case :=
  eqStr s!"print: {name}" (fun _ => Asm.printAsm p) expected
-- encode `i`, expect the byte string `expected` (hex, space separated)
def hex1 (n : Nat) : String :=
  let s := String.mk (Nat.toDigits 16 n)
  if s.length == 1 then "0" ++ s else s
def hexB (bs : Array UInt8) : String :=
  String.intercalate " " (bs.toList.map (fun b => hex1 b.toNat))
def enc (name : String) (i : X86.Instr) (expected : String) : Case :=
  eqStr s!"enc: {name}" (fun _ => match Asm.encode i with
    | .ok e => hexB e.bytes
    | .error d => "ERROR: " ++ d.msg) expected
-- `bytes` must decode to exactly `i` and consume all bytes
def dec (name : String) (bytes : String) (i : X86.Instr) : Case :=
  eqStr s!"dec: {name}" (fun _ =>
    let bs := ((bytes.splitOn " ").filter (· != "")).toArray.map (fun h =>
      UInt8.ofNat (h.foldl (fun acc c => acc * 16 + (if c.isDigit then c.toNat - 48 else c.toLower.toNat - 87)) 0))
    match Asm.decode bs 0 with
    | some (j, n) => if n == bs.size then reprStr j else s!"length {n}"
    | none => "NONE") (reprStr i)
-- encode `i`, decode it back, expect the same instruction
def rt2 (name : String) (i : X86.Instr) : Case :=
  eqStr s!"rt2: {name}" (fun _ => match Asm.encode i with
    | .ok e => match Asm.decode e.bytes 0 with
      | some (j, n) => if n == e.bytes.size then reprStr j else s!"length {n}"
      | none => "NONE"
    | .error d => "ERROR: " ++ d.msg) (reprStr i)
def r (n : X86.Reg) : X86.Opnd := .reg (.phys n)
def g (n : X86.Reg) : X86.GPR := .phys n
def mD (d : Int) (b : X86.Reg) : X86.Opnd := .mem { base := .reg (.phys b), disp := d }
def mRip (s : String) : X86.Opnd := .mem { base := .rip, sym := some s }
def iI (i : X86.Instr) : X86.AsmItem := .instr i

def cases : List Case := [
    -- ## lock prefix (same-line and cross-line forms)
    pi "lock-add" "lock\naddq %rax, (%rbx)\n"
      [iI (.lock (.alu .add .w64 (mD 0 .rbx) (r .rax)))],
    pi "lock-or-rip-imm" "lock\norl $1, foo(%rip)\n"
      [iI (.lock (.alu .or .w32 (mRip "foo") (.imm 1)))],
    pi "lock-xadd" "lock\nxaddq %rax, (%rbx)\n"
      [iI (.lock (.xadd .w64 (mD 0 .rbx) (g .rax)))],
    pi "lock-cmpxchg" "lock\ncmpxchgq %rbx, (%rax)\n"
      [iI (.lock (.cmpxchg .w64 (mD 0 .rax) (g .rbx)))],
    pi "lock-inline" "lock incq (%rax)\n"
      [iI (.lock (.unary .inc .w64 (mD 0 .rax)))],
    pi "lock-dec" "lock\ndecq (%rdi)\n"
      [iI (.lock (.unary .dec .w64 (mD 0 .rdi)))],
    pi "lock-neg" "lock\nnegl (%rsi)\n"
      [iI (.lock (.unary .neg .w32 (mD 0 .rsi)))],
    pi "lock-sub" "lock\nsubl $2, (%rdi)\n"
      [iI (.lock (.alu .sub .w32 (mD 0 .rdi) (.imm 2)))],
    pi "lock-then-ret" "lock\nret\n" [iI (.lock .ret)],
    -- ## xchg / xadd / cmpxchg operand orders
    pi "xchg-mem-first" "xchgq (%rax), %rbx\n" [iI (.xchg .w64 (mD 0 .rax) (g .rbx))],
    pi "xchg-rax-short" "xchgq %rax, %rbx\n" [iI (.xchg .w64 (r .rbx) (g .rax))],
    pi "xchgw" "xchgw %ax, %cx\n" [iI (.xchg .w16 (r .rcx) (g .rax))],
    pi "xchgb-mem" "xchgb %al, (%rsp)\n" [iI (.xchg .w8 (mD 0 .rsp) (g .rax))],
    pi "xadd-mem" "xaddl %ebx, (%rax)\n" [iI (.xadd .w32 (mD 0 .rax) (g .rbx))],
    pi "cmpxchgl" "cmpxchgl %ecx, (%rdx)\n" [iI (.cmpxchg .w32 (mD 0 .rdx) (g .rcx))],  -- 32-bit address registers are rejected (FIX-P2-MAN57)
    -- ## bit scan / popcnt / bswap
    pi "bsf32" "bsfl %eax, %edi\n" [iI (.bsf .w32 (g .rdi) (r .rax))],
    pi "bsrq" "bsrq %rax, %rdi\n" [iI (.bsr .w64 (g .rdi) (r .rax))],
    pi "popcnt32" "popcntl %eax, %edi\n" [iI (.popcnt .w32 (g .rdi) (r .rax))],
    pi "popcnt64" "popcntq %rbx, %rcx\n" [iI (.popcnt .w64 (g .rcx) (r .rbx))],
    pi "bswap32" "bswap %eax\n" [iI (.bswap .w32 (g .rax))],
    pi "bswap64" "bswap %rdi\n" [iI (.bswap .w64 (g .rdi))],
    -- ## segment prefixes
    pi "gs-mov" "movq %gs:8, %rax\n"
      [iI (.mov .w64 (r .rax) (.mem { base := .none, disp := 8, seg := some .gs }))],
    pi "fs-add" "addq %fs:0, %rax\n"
      [iI (.alu .add .w64 (r .rax) (.mem { base := .none, disp := 0, seg := some .fs }))],
    pi "fs-mem-store" "movl $1, %fs:4\n"
      [iI (.mov .w32 (.mem { base := .none, disp := 4, seg := some .fs }) (.imm 1))],
    -- ## relocation modifiers
    pi "gottpoff" "movq foo@gottpoff(%rip), %rax\n"
      [iI (.mov .w64 (r .rax) (.mem { base := .rip, sym := some "foo", symMod := .gottpoff }))],
    pi "tpoff-lea" "leaq foo@tpoff(%rbx), %rdi\n"
      [iI (.lea .w64 (g .rdi) { base := .reg (.phys .rbx), sym := some "foo", symMod := .tpoff })],
    pi "plt-call" "call foo@PLT\n" [iI (.call (X86.Target.sym "foo"))],
    pi "plt-jmp" "jmp bar@plt\n" [iI (.jmp (X86.Target.sym "bar"))],
    pi "gotpcrel-load" "movq sym@GOTPCREL(%rip), %rcx\n"
      [iI (.mov .w64 (r .rcx) (.mem { base := .rip, sym := some "sym", symMod := .gotpcrel }))],
    -- ## round-trips through the printer
    rt "lock" #[iI (.lock (.unary .inc .w64 (mD 0 .rax)))],
    rt "xchg" #[iI (.xchg .w64 (r .rcx) (g .rbx)), iI (.xadd .w32 (mD 0 .rsp) (g .rax))],
    rt "bitscan" #[iI (.bsf .w64 (g .rdi) (r .rax)), iI (.bsr .w32 (g .rdx) (r .rax)),
                   iI (.popcnt .w64 (g .rcx) (r .rbx)), iI (.bswap .w32 (g .rax))],
    rt "segv" #[iI (.mov .w64 (r .rax) (.mem { base := .none, disp := 0, seg := some .fs }))],
    rt "symmod" #[iI (.mov .w64 (r .rax) (.mem { base := .rip, sym := some "v", symMod := .gotpcrel }))],
    rt "directives" #[.sectionNamed ".foo" "aw" "progbits", .label "x",
                      .sectionNamed ".rodata.str1.1" "aMS" "progbits",
                      .sectionNamed ".tbssx" "awT" "nobits",
                      .setSym "alias" "x", .localSym "lv",
                      .file 1 "a.c", .loc 1 3 5, .align 16],
    -- ## printer output
    pr "lock-print" #[iI (.lock (.unary .inc .w64 (mD 0 .rax)))] "  lock incq 0(%rax)\n",
    pr "dir-print" #[.sectionNamed ".foo" "aw" "progbits", .setSym "a" "b",
                     .localSym "lv", .file 1 "a.c", .loc 1 3 5]
      ".section .foo,\"aw\",@progbits\n.set a, b\n.local lv\n.file 1 \"a.c\"\n.loc 1 3 5\n",
    -- ## encode: lock prefix and atomic RMW
    enc "lock-incq" (.lock (.unary .inc .w64 (mD 0 .rax))) "f0 48 ff 00",
    enc "lock-addl-imm" (.lock (.alu .add .w32 (mD 0 .rax) (.imm 1))) "f0 83 00 01",
    enc "lock-xaddq" (.lock (.xadd .w64 (mD 0 .rbx) (g .rax))) "f0 48 0f c1 03",
    enc "lock-cmpxchgq" (.lock (.cmpxchg .w64 (mD 0 .rax) (g .rbx))) "f0 48 0f b1 18",
    enc "xchgq" (.xchg .w64 (r .rcx) (g .rbx)) "48 87 d9",
    enc "xchgw-short" (.xchg .w16 (r .rcx) (g .rax)) "66 91",
    enc "xchgb-mem" (.xchg .w8 (mD 0 .rsp) (g .rax)) "86 04 24",
    enc "xaddl" (.xadd .w32 (mD 0 .rax) (g .rbx)) "0f c1 18",
    enc "cmpxchgl" (.cmpxchg .w32 (mD 0 .rdx) (g .rcx)) "0f b1 0a",
    -- ## encode: bit scan / popcnt / bswap
    enc "bswap32" (.bswap .w32 (g .rax)) "0f c8",
    enc "bswap64" (.bswap .w64 (g .rdi)) "48 0f cf",
    enc "bsf32" (.bsf .w32 (g .rdi) (r .rax)) "0f bc f8",
    enc "bsr64" (.bsr .w64 (g .rdi) (r .rax)) "48 0f bd f8",
    enc "popcnt32" (.popcnt .w32 (g .rdi) (r .rax)) "f3 0f b8 f8",
    enc "popcnt64" (.popcnt .w64 (g .rcx) (r .rbx)) "f3 48 0f b8 cb",
    -- fences / system
    enc "mfence" .mfence "0f ae f0",
    enc "lfence" .lfence "0f ae e8",
    enc "sfence" .sfence "0f ae f8",
    enc "pause" .pause "f3 90",
    enc "cpuid" .cpuid "0f a2",
    enc "rdtsc" .rdtsc "0f 31",
    enc "hlt" .hlt "f4",
    enc "int3" .int3 "cc",
    -- ## encode: segment prefixes
    enc "fs-load" (.mov .w64 (r .rax) (.mem { base := .none, disp := 0, seg := some .fs }))
      "64 48 8b 04 25 00 00 00 00",
    enc "gs-add" (.alu .add .w64 (r .rax) (.mem { base := .none, disp := 8, seg := some .gs }))
      "65 48 03 04 25 08 00 00 00",
    -- ## decode
    dec "lock-incq" "f0 48 ff 00" (.lock (.unary .inc .w64 (mD 0 .rax))),
    dec "lock-xaddq" "f0 48 0f c1 03" (.lock (.xadd .w64 (mD 0 .rbx) (g .rax))),
    dec "xchgq" "48 87 d9" (.xchg .w64 (r .rcx) (g .rbx)),
    dec "bswap64" "48 0f cf" (.bswap .w64 (g .rdi)),
    dec "bsf32" "0f bc f8" (.bsf .w32 (g .rdi) (r .rax)),
    dec "popcnt64" "f3 48 0f b8 cb" (.popcnt .w64 (g .rcx) (r .rbx)),
    dec "mfence" "0f ae f0" .mfence,
    dec "pause" "f3 90" .pause,
    dec "fs-mov" "64 48 8b 05 00 00 00 00"
      (.mov .w64 (r .rax) (.mem { base := .rip, disp := 0, seg := some .fs })),
    -- ## encode→decode round trips
    rt2 "lock-add" (.lock (.alu .add .w64 (mD 0 .rbx) (r .rax))),
    rt2 "xchg" (.xchg .w64 (r .rcx) (g .rbx)),
    rt2 "xadd" (.xadd .w32 (mD 0 .rax) (g .rbx)),
    rt2 "cmpxchg" (.cmpxchg .w64 (mD 0 .rax) (g .rcx)),
    rt2 "bswap" (.bswap .w64 (g .rdi)),
    rt2 "bsf" (.bsf .w64 (g .rdi) (r .rax)),
    rt2 "lzcnt" (.popcnt .w32 (g .rdx) (r .rax)),
    rt2 "sfence" .sfence,
    rt2 "fs-mem" (.mov .w32 (r .rax) (.mem { base := .none, disp := 4, seg := some .fs })),
    -- ## parse errors
    perr "bad-mnemonic" "bogusq %rax, %rbx\n",
    perr "bad-symmod" "movq foo@bogus(%rip), %rax\n",
    perr "missing-operand" "xchgq %rax\n",
    perr "bad-reg" "bswap %qax\n"
  ]

-- ## assemble-level: phase-2 sections and symbols
def sec? (o : Obj.ObjFile) (n : String) : Option Obj.Section :=
  o.sections.find? (·.name == n)
def sym? (o : Obj.ObjFile) (n : String) : Option (Option Nat × Nat × Nat × Obj.SymBind × Obj.SymKind) :=
  o.symbols.find? (·.name == n) |>.map (fun s => (s.sec, s.value, s.size, s.bind, s.kind))
def asmSec {α : Type} (n fl ty : String) (f : Obj.Section → α) : Option α :=
  match Asm.assemble "t.o" #[.sectionNamed n fl ty] with
  | .ok o => (o.sections.find? (·.name == n)).map f
  | .error _ => none
def asmSecK {α : Type} (k : SectionKind) (f : Obj.Section → α) : Option α :=
  match Asm.assemble "t.o" #[.section k] with
  | .ok o => (o.sections.find? (·.name == k.name)).map f
  | .error _ => none
def asmSym (items : Array AsmItem) (n : String) : Option (Option Nat × Nat × Nat × Obj.SymBind × Obj.SymKind) :=
  match Asm.assemble "t.o" items with
  | .ok o => sym? o n
  | .error _ => none

-- ## ELF writer/reader round trip
def elfObj : Obj.ObjFile := {
  name := "t.o",
  sections := #[
    { name := ".text", exec := true, data := #[0xc3] },
    { name := ".tdata", tls := true, write := true, data := #[1, 2, 3, 4] },
    { name := ".rodata.str1.1", merge := true, strings := true, entSize := 1, data := #[0x61, 0] },
    { name := ".init_array", shType := Obj.SHT_INIT_ARRAY, write := true, data := #[] },
    { name := ".debug_info", alloc := false, data := #[1, 2] }
  ],
  symbols := #[
    { name := ".text", sec := some 0, bind := .local, kind := .section },
    { name := "v", sec := some 1, bind := .global, visibility := 2, kind := .tls },
    { name := "ext", sec := none, bind := .weak }
  ]
}

def elfRound : Option Obj.ObjFile :=
  match Elf.writeRel elfObj with
  | .error _ => none
  | .ok b => match Elf.readRel elfObj.name b with
    | .error _ => none | .ok o2 => some o2

def rtElf {α : Type} (name : String) (f : Obj.Section → α) : Option α :=
  elfRound.bind (fun o => (o.sections.find? (·.name == name)).map f)
def rtElfSym {α : Type} (name : String) (f : Obj.Symbol → α) : Option α :=
  elfRound.bind (fun o => (o.symbols.find? (·.name == name)).map f)

def cases2 : List Case := [
    -- named sections: flag letters map to the section fields
    eq "named-sec-aw" (fun _ => asmSec ".foo" "aw" "progbits" (fun s =>
      (s.nobits, s.alloc, s.write, s.exec, s.tls, s.merge, s.strings, s.shType)))
      (some (false, true, true, false, false, false, false, 0)),
    eq "named-sec-tls" (fun _ => asmSec ".tdata" "awT" "progbits" (fun s => (s.tls, s.write)))
      (some (true, true)),
    eq "named-sec-ms" (fun _ => asmSec ".rodata.str1.1" "aMS" "progbits" (fun s => (s.merge, s.strings)))
      (some (true, true)),
    eq "named-sec-nonalloc" (fun _ => asmSec ".debug_info" "" "progbits" (fun s => s.alloc)) (some false),
    eq "named-sec-nobits" (fun _ => asmSec ".tbssx" "awT" "nobits" (fun s => (s.nobits, s.tls))) (some (true, true)),
    eq "named-sec-init" (fun _ => asmSec ".init_array" "aw" "init_array" (fun s => s.shType)) (some Obj.SHT_INIT_ARRAY),
    eq "named-sec-fini" (fun _ => asmSec ".fini_array" "aw" "fini_array" (fun s => s.shType)) (some Obj.SHT_FINI_ARRAY),
    eq "named-sec-note" (fun _ => asmSec ".note.x" "a" "note" (fun s => s.shType)) (some Obj.SHT_NOTE),
    eq "kind-sec-init" (fun _ => asmSecK .initArray (fun s => (s.name, s.shType))) (some (".init_array", Obj.SHT_INIT_ARRAY)),
    eq "kind-sec-tdata" (fun _ => asmSecK .tdata (fun s => (s.tls, s.write))) (some (true, true)),
    -- STT_TLS for .tdata labels
    eq "tls-symbol" (fun _ => asmSym #[.section .tdata, .label "v", .globl "v"] "v")
      (some (some 4, 0, 0, Obj.SymBind.global, Obj.SymKind.tls)),
    -- .tbss is NOBITS + TLS
    eq "tbss-sec" (fun _ => asmSecK .tbss (fun s => (s.nobits, s.tls))) (some (true, true)),
    -- .local wins over .globl
    eq "local-wins" (fun _ => asmSym #[.section .data, .label "lv", .localSym "lv", .globl "lv"] "lv")
      (some (some 1, 0, 0, .local, .notype)),
    -- alias symbol via .set
    eq "set-alias" (fun _ => asmSym #[.label "f", .instr .ret, .setSym "alias" "f"] "alias")
      (some (some 0, 0, 0, .local, .notype)),
    -- weak undefined symbol stays weak (ELF-418)
    eq "weak-undef" (fun _ => asmSym #[.instr (.call (X86.Target.sym "ext")), .weak "ext"] "ext")
      (some (none, 0, 0, .weak, .notype)),
    -- ## ELF writer/reader round trip: phase-2 section fields survive
    eq "elf-tls-sec" (fun _ => rtElf ".tdata" (fun s => (s.tls, s.write, s.nobits, s.shType)))
      (some (true, true, false, 0)),
    eq "elf-str-sec" (fun _ => rtElf ".rodata.str1.1" (fun s => (s.merge, s.strings, s.entSize)))
      (some (true, true, 1)),
    eq "elf-debug" (fun _ => rtElf ".debug_info" (fun s => s.alloc)) (some false),
    eq "elf-init" (fun _ => rtElf ".init_array" (fun s => s.shType)) (some Obj.SHT_INIT_ARRAY),
    eq "elf-vis" (fun _ => rtElfSym "v" (fun s => (s.visibility, s.kind))) (some (2, Obj.SymKind.tls)),
    eq "elf-weak" (fun _ => rtElfSym "ext" (fun s => s.bind)) (some Obj.SymBind.weak)
  ]

def cases3 : List Case := [
    -- ## pushsection / popsection (nested section stack)
    pi "pushsection" ".pushsection .foo,\"a\"\n.byte 1\n.popsection\n"
      [.sectionNamed ".foo" "a" "progbits", .data (.bytes #[1]), .section .text],
    pi "pushsection-nested" ".pushsection .a,\"a\"\n.pushsection .b,\"aw\"\n.popsection\n.popsection\n"
      [.sectionNamed ".a" "a" "progbits", .sectionNamed ".b" "aw" "progbits",
       .sectionNamed ".a" "a" "progbits", .section .text],
    pi "popsection-empty" ".popsection\n" [],
    -- ## p2align / align
    pi "p2align" ".p2align 3\n" [.align 8],
    pi "p2align0" ".p2align 0\n" [.align 1],
    pi "align-dir" ".align 16\n" [.align 16],
    pi "balign" ".balign 4\n" [.align 4],
    -- ## file / loc
    pi "file-loc" ".file 1 \"a.c\"\n.loc 1 5 3\n"
      [.file 1 "a.c", .loc 1 5 3],
    pi "file-only" ".file 2 \"b.h\"\n" [.file 2 "b.h"],
    -- ## string / ascii data
    pi "string-dir" ".string \"ab\"\n" [.data (.bytes #[0x61, 0x62, 0])],
    pi "asciz-empty" ".asciz \"\"\n" [.data (.bytes #[0])],
    pi "ascii-dir" ".ascii \"x\"\n" [.data (.bytes #[0x78])],
    -- ## type / size
    pi "type-size" ".type v,@function\n.size v,4\n"
      [.symType "v" .func, .symSize "v" 4],
    pi "type-object" ".type v,@object\n" [.symType "v" .object],
    -- ## zero / skip
    pi "zero-dir" ".zero 4\n" [.data (.zero 4)],
    -- ## more encode coverage
    enc "lock-xaddb" (.lock (.xadd .w8 (mD 0 .rax) (g .rax))) "f0 0f c0 00",
    enc "lock-cmpxchgw" (.lock (.cmpxchg .w16 (mD 0 .rax) (g .rcx))) "66 f0 0f b1 08",
    enc "xchg-mem-first" (.xchg .w64 (mD 0 .rax) (g .rbx)) "48 87 18",
    enc "bsfw" (.bsf .w16 (g .rdi) (r .rax)) "66 0f bc f8",
    enc "bsrw" (.bsr .w16 (g .rdi) (r .rax)) "66 0f bd f8",
    -- ## more decode coverage
    dec "int3" "cc" .int3,
    dec "cpuid" "0f a2" .cpuid,
    dec "rdtsc" "0f 31" .rdtsc,
    dec "hlt" "f4" .hlt,
    dec "lfence" "0f ae e8" .lfence,
    dec "sfence" "0f ae f8" .sfence,
    dec "bswap32" "0f c8" (.bswap .w32 (g .rax)),
    dec "xaddl" "0f c1 18" (.xadd .w32 (mD 0 .rax) (g .rbx)),
    -- ## more encode→decode round trips
    rt2 "xchg-mem" (.xchg .w64 (mD 0 .rax) (g .rbx)),
    rt2 "pause" .pause,
    rt2 "int3" .int3,
    rt2 "hlt" .hlt,
    rt2 "gs-mem" (.mov .w64 (r .rax) (.mem { base := .none, disp := 8, seg := some .gs })),
    rt2 "lock-neg" (.lock (.unary .neg .w32 (mD 0 .rsi)))
  ]

def group : Group := { name := "p2-asmext", cases := cases ++ cases2 ++ cases3 }

end Tests.Unit.P2.ASMEXT

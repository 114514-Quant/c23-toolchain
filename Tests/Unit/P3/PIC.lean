/-
  Tests.Unit.P3.PIC — unit tests of task PH2-P3-PIC (group "p3-pic", phase 2 P3 / ELEC-500):
  -fPIC code generation (GOT/PLT access to preemptible symbols, initial-exec TLS) and GOT
  handling in the static linker.
  Case names must start with the prefix "p3-pic:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.PIC
open C23 C23.Test C23.X86 C23.CG C23.Asm

/-- `eq` with the actual value given directly instead of as a thunk. -/
def eqv {α : Type} [BEq α] [Repr α] (name : String) (actual : α) (expected : α) : Case :=
  eq name (fun _ => actual) expected

/- ### helpers -/

/-- `some (f a)` when the stage succeeded, `none` on error. -/
def onOk {α β : Type} (f : α → β) (r : CResult α) : Option β :=
  match r with | .ok a => some (f a) | .error _ => none

/-- Assemble + assemble source text into a relocatable object (`none` on any failure). -/
def asmSrc (t : String) : Option Obj.ObjFile :=
  match Asm.parseAsm "t.s" t with
  | .ok items =>
    match Asm.assemble "t.o" items with
    | .ok o => some o
    | .error _ => none
  | .error _ => none

/-- Relocations of section `i` as (offset, type, symbol) triples. -/
def srel (o : Option Obj.ObjFile) (i : Nat) : Option (Array (Nat × Obj.RelocType × String)) :=
  o.map (fun f => f.sections[i]!.relocs.map (fun r => (r.offset, r.type, r.sym)))

/-- A module with one preemptible global `g`, one static global `s`, no functions. -/
def modG : IR.Module :=
  { globals := #[{ name := "g", size := 4, align := 4, init := none },
                 { name := "s", size := 4, align := 4, isStatic := true, init := none }],
    funcs := #[], externs := [] }

/-- Machine function with `nGV` virtual GPRs and the given items. -/
def mfn (nGV : Nat) (items : Array MItem) : MFunc := { name := "t", items := items, numGVirt := nGV }

/-- Look up a symbol address in the linked image's symbol table. -/
def imgSym (img : Obj.ExecImage) (n : String) : Option Nat :=
  img.symbols.find? (fun s => s.1 == n) |>.map (fun s => s.2.1)

/-- Read one byte at a virtual address of the image. -/
def imgByte (img : Obj.ExecImage) (addr : Nat) : Option Nat :=
  img.segments.find? (fun s => addr ≥ s.vaddr && addr < s.vaddr + s.data.size) |>.map (fun s =>
    s.data[addr - s.vaddr]!.toNat)

/-- Read the little-endian 8-byte value at a virtual address of the image. -/
def imgRead8 (img : Obj.ExecImage) (addr : Nat) : Option Nat :=
  img.segments.find? (fun s => addr ≥ s.vaddr && addr + 8 ≤ s.vaddr + s.data.size) |>.map (fun s =>
    (List.range 8).foldl (fun acc k => acc + (s.data[addr - s.vaddr + k]!.toNat * 2^(8*k))) 0)

/-- Little-endian signed 32-bit value from four bytes. -/
def leI32b (b0 b1 b2 b3 : Nat) : Int :=
  let v := b0 + b1 * 256 + b2 * 65536 + b3 * 16777216
  if v ≥ 2147483648 then v - 4294967296 else v

/- ### the PIC rewrite pass (C23.CG.Pic) -/

def cases : List Case := [

  check "p3-pic: picPreemptible classification"
    (fun _ => !picPreemptible ["s"] ".L1" && !picPreemptible ["s"] "s" &&
      picPreemptible ["s"] "g" && picPreemptible [] "ext")
    "expected .L labels and static names non-preemptible, other symbols preemptible",

  eqv "p3-pic: picStaticNames collects static globals"
    (picStaticNames modG) ["s"],

  eqv "p3-pic: mov through a preemptible global gets a GOT load"
    (picRewrite modG (mfn 8 #[.instr (.mov .w64 (.reg (.virt 0)) (.mem { base := .rip, sym := some "g" }))])).items
    #[.instr (.mov .w64 (.reg (.virt 8)) (.mem { base := .rip, sym := some "g", symMod := .gotpcrel })),
      .instr (.mov .w64 (.reg (.virt 0)) (.mem { base := .reg (.virt 8) }))],

  eqv "p3-pic: lea with an offset gets GOT load + add"
    (picRewrite modG (mfn 8 #[.instr (.lea .w64 (.virt 0) { base := .rip, sym := some "g", disp := 8 })])).items
    #[.instr (.mov .w64 (.reg (.virt 0)) (.mem { base := .rip, sym := some "g", symMod := .gotpcrel })),
      .instr (.alu .add .w64 (.reg (.virt 0)) (.imm 8))],

  eqv "p3-pic: lea without an offset is a plain GOT load"
    (picRewrite modG (mfn 8 #[.instr (.lea .w64 (.virt 0) { base := .rip, sym := some "g" })])).items
    #[.instr (.mov .w64 (.reg (.virt 0)) (.mem { base := .rip, sym := some "g", symMod := .gotpcrel }))],

  eqv "p3-pic: references to static symbols stay direct"
    (picRewrite modG (mfn 8 #[.instr (.lea .w64 (.virt 0) { base := .rip, sym := some "s" })])).items
    #[.instr (.lea .w64 (.virt 0) { base := .rip, sym := some "s" })],

  eqv "p3-pic: call to a preemptible function becomes @PLT"
    (picRewrite modG (mfn 8 #[.instr (.call (.sym "f"))])).items
    #[.instr (.call (.sym "f@PLT"))],

  eqv "p3-pic: call to a local label stays direct"
    (picRewrite modG (mfn 8 #[.instr (.call (.sym ".L1"))])).items
    #[.instr (.call (.sym ".L1"))],

  eqv "p3-pic: tail jmp to a preemptible function goes through the GOT"
    (picRewrite modG (mfn 8 #[.instr (.jmp (.sym "f"))])).items
    #[.instr (.mov .w64 (.reg (.virt 8)) (.mem { base := .rip, sym := some "f", symMod := .gotpcrel })),
      .instr (.jmp (.ind (.reg (.virt 8))))],

  eqv "p3-pic: TLS lea becomes initial-exec (gottpoff GOT load + indexed lea)"
    (picRewrite modG (mfn 8 #[.instr (.lea .w64 (.virt 0) { base := .reg (.virt 1), sym := some "x", symMod := .tpoff })])).items
    #[.instr (.mov .w64 (.reg (.virt 8)) (.mem { base := .rip, sym := some "x", symMod := .gottpoff })),
      .instr (.lea .w64 (.virt 0) { base := .reg (.virt 1), index := some (.virt 8, 1) })],

  eqv "p3-pic: picRewrite grows numGVirt for fresh GOT-load registers"
    (picRewrite modG (mfn 8 #[.instr (.mov .w64 (.reg (.virt 0)) (.mem { base := .rip, sym := some "g" }))])).numGVirt
    9,

/- ### GOT relocation selection (C23.Asm.Assemble) -/

  eqv "p3-pic: movq x@GOTPCREL(%rip) assembles to REX_GOTPCRELX"
    (srel (asmSrc "\t.text\n\tmovq g@GOTPCREL(%rip), %rax\n") 0)
    (some #[(3, .rexGotpcrelx, "g")]),

  eqv "p3-pic: movl x@GOTPCREL(%rip) assembles to GOTPCRELX"
    (srel (asmSrc "\t.text\n\tmovl g@GOTPCREL(%rip), %eax\n") 0)
    (some #[(2, .gotpcrelx, "g")]),

  eqv "p3-pic: movq x@gottpoff(%rip) assembles to GOTTPOFF"
    (srel (asmSrc "\t.text\n\tmovq x@gottpoff(%rip), %rax\n") 0)
    (some #[(3, .gottpoff, "x")]),

  eqv "p3-pic: call f@PLT assembles to PLT32 with the suffix stripped"
    (srel (asmSrc "\t.text\n\tcall f@PLT\n") 0)
    (some #[(1, .plt32, "f")]),

  eqv "p3-pic: call to an external symbol upgrades to PLT32"
    (srel (asmSrc "\t.text\n\tcall ext\n") 0)
    (some #[(1, .plt32, "ext")]),

  eqv "p3-pic: jmp to an external symbol keeps PC32"
    (srel (asmSrc "\t.text\n\tjmp ext\n") 0)
    (some #[(1, .pc32, "ext")]),

  eqv "p3-pic: gotpcrelKind picks GOTPCRELX for an indirect call through the GOT"
    (gotpcrelKind #[0xFF, 0x15, 0, 0, 0, 0] 0)
    .gotpcrelx,

  eqv "p3-pic: gotpcrelKind picks GOTPCREL for a lea"
    (gotpcrelKind #[0x48, 0x8D, 0x05, 0, 0, 0, 0] 0)
    .gotpcrel,

  eqv "p3-pic: gotpcrelKind picks REX_GOTPCRELX for a REX.W mov load"
    (gotpcrelKind #[0x48, 0x8B, 0x05, 0, 0, 0, 0] 0)
    .rexGotpcrelx,

/- ### GOT in the static linker (C23.Link.Layout) -/

  eqv "p3-pic: GOTPCREL resolves to a GOT slot holding the symbol address"
    (match asmSrc "\t.text\n\t.globl _start\n_start:\nf:\n\tmovq ext@GOTPCREL(%rip), %rax\n\tret\n",
          asmSrc "\t.text\n\t.globl ext\next:\n\tret\n" with
     | some oa, some ob =>
         onOk (fun img =>
           match imgSym img "ext", imgSym img "_start" with
           | some extA, some fA =>
               let disp := leI32b (imgByte img (fA + 3) |>.getD 999) (imgByte img (fA + 4) |>.getD 999)
                                  (imgByte img (fA + 5) |>.getD 999) (imgByte img (fA + 6) |>.getD 999)
               let got : Int := (fA + 7) + disp
               imgRead8 img (if got ≥ 0 then got.toNat else 0) == some extA
           | _, _ => false) (Link.link {} #[oa, ob])
     | _, _ => none)
    (some true),

  eqv "p3-pic: no GOT relocations leaves the read-only layout unchanged"
    (match asmSrc "\t.text\n\t.globl _start\n_start:\n\tret\n\t.section .rodata\n\t.byte 1, 2, 3\n" with
     | some oa => onOk (fun img => (img.sections.find? (·.name == ".rodata")).map (·.size)) (Link.link {} #[oa])
     | none => none)
    (some (some 3))
]

def group : Group := { name := "p3-pic", cases := cases }

end Tests.Unit.P3.PIC

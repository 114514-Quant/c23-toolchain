/-
  Tests.Unit.Impl.W2_ASSEMBLE — implementer-owned unit tests of task W2-ASSEMBLE (group "impl-w2-assemble").
  Focused tests for C23.Asm.Assemble: branch relaxation (rel8/rel32, iterated to a fixed point),
  .L local labels, weak symbols, cross-section references via section symbols, data relocations
  and alignment padding.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_ASSEMBLE
open C23 C23.Test C23.X86

def bs : List Nat → Array UInt8 := fun l => (l.map UInt8.ofNat).toArray

def onOk {α β : Type} (f : α → β) (r : CResult α) : Option β :=
  match r with | .ok a => some (f a) | .error _ => none

def asm (items : Array AsmItem) : CResult Obj.ObjFile := Asm.assemble "t.o" items

def sdata (o : Obj.ObjFile) (i : Nat) : Array UInt8 := o.sections[i]!.data
def ssize (o : Obj.ObjFile) (i : Nat) : Nat := o.sections[i]!.size
def salign (o : Obj.ObjFile) (i : Nat) : Nat := o.sections[i]!.align

def srel (o : Obj.ObjFile) (i : Nat) : Array (Nat × Obj.RelocType × String × Int) :=
  o.sections[i]!.relocs.map (fun r => (r.offset, r.type, r.sym, r.addend))

def sym? (o : Obj.ObjFile) (n : String) : Option (Option Nat × Nat × Nat × Obj.SymBind × Obj.SymKind) :=
  o.symbols.find? (·.name == n) |>.map (fun s => (s.sec, s.value, s.size, s.bind, s.kind))

def symE (sec : Option Nat) (v sz : Nat) (b : Obj.SymBind) (k : Obj.SymKind) :
    Option (Option Nat × Nat × Nat × Obj.SymBind × Obj.SymKind) := some (sec, v, sz, b, k)

def group : Group := { name := "impl-w2-assemble", cases := cases }
where
  cases : List Case := [
    -- branch relaxation: a backward jmp to a near local label uses the 2-byte rel8 form
    eq "relax: jmp backward short" (fun _ => onOk (sdata · 0)
      (asm #[.label "f", .instr .ret, .instr (.jmp (.sym "f"))]))
      (some (bs [0xc3, 0xeb, 0xfd])),
    -- branch relaxation: a backward jcc to a near local label uses the 2-byte rel8 form
    eq "relax: jcc backward short" (fun _ => onOk (sdata · 0)
      (asm #[.label "f", .instr .ret, .instr (.jcc .e "f")]))
      (some (bs [0xc3, 0x74, 0x0fd])),
    -- relaxation keeps rel32 when the rel8 field cannot reach (displacement 128 > 127)
    eq "relax: jmp rel32 past boundary" (fun _ => onOk (fun o => ((sdata o 0)[0]!, (sdata o 0)[1]!, ssize o 0))
      (asm (#[.instr (.jmp (.sym "f"))] ++ Array.mkArray 125 (.instr .nop) ++ #[.label "f", .instr .ret])))
      (some (0xe9, 0x7d, 131)),
    -- relaxation picks rel8 exactly at the boundary (displacement 127)
    eq "relax: jmp rel8 at boundary" (fun _ => onOk (fun o => ((sdata o 0)[0]!, (sdata o 0)[1]!, ssize o 0))
      (asm (#[.instr (.jmp (.sym "f"))] ++ Array.mkArray 124 (.instr .nop) ++ #[.label "f", .instr .ret])))
      (some (0xeb, 0x7c, 127)),
    -- shrinking earlier branches lets a farther branch relax too (iterated to a fixed point)
    eq "relax: cascade of three jmps" (fun _ => onOk (fun o => (ssize o 0, (sdata o 0)[0]!, (sdata o 0)[1]!))
      (asm (#[.instr (.jmp (.sym "T")), .instr (.jmp (.sym "T")), .instr (.jmp (.sym "T"))]
            ++ Array.mkArray 120 (.instr .nop) ++ #[.label "T", .instr .ret])))
      (some (127, 0xeb, 0x7c)),
    -- a far conditional branch stays in the 6-byte rel32 form
    eq "relax: far jcc stays rel32" (fun _ => onOk (fun o => ((sdata o 0)[0]!, (sdata o 0)[1]!, (sdata o 0)[2]!, ssize o 0))
      (asm (#[.instr (.jcc .e "f")] ++ Array.mkArray 200 (.instr .nop) ++ #[.label "f", .instr .ret])))
      (some (0x0f, 0x84, 0xc8, 207)),
    -- a branch to an undefined symbol keeps the rel32 form and a pc32 relocation
    eq "relax: external jmp keeps relocation" (fun _ => onOk (fun o => (sdata o 0, srel o 0))
      (asm #[.instr (.jmp (.sym "ext"))]))
      (some (bs [0xe9, 0, 0, 0, 0], #[(1, Obj.RelocType.pc32, "ext", -4)])),
    -- a branch to a same-section global symbol is not relaxed (the linker may override it)
    eq "relax: jmp to global not relaxed" (fun _ => onOk (fun o => (sdata o 0, srel o 0))
      (asm #[.label "main", .instr (.jmp (.sym "f")), .label "f", .instr .ret, .globl "f"]))
      (some (bs [0xe9, 0, 0, 0, 0, 0xc3], #[(1, Obj.RelocType.pc32, "f", -4)])),
    -- .L labels are branch targets but never emitted into the symbol table
    eq "local: .L branch resolved, not emitted" (fun _ => onOk (fun o => (sdata o 0, sym? o ".L1"))
      (asm #[.label "main", .instr (.jmp (.sym ".L1")), .label ".L1", .instr .ret]))
      (some (bs [0xeb, 0x00, 0xc3], none)),
    -- a reference to a .L label in another section is relocated against the section symbol
    eq "local: .L cross-section via section symbol" (fun _ => onOk (fun o => srel o 0)
      (asm #[.section .rodata, .label ".Lmsg", .data (.bytes (bs [7])),
            .section .text, .instr (.lea .w64 (.phys .rax) { base := .rip, sym := some ".Lmsg" })]))
      (some #[(3, Obj.RelocType.pc32, ".rodata", -4)]),
    -- weak symbols keep their bind, type and size
    eq "symbol: weak with type and size" (fun _ => onOk (sym? · "w")
      (asm #[.weak "w", .label "w", .instr .ret, .symType "w" .object, .symSize "w" 4]))
      (symE (some 0) 0 4 Obj.SymBind.weak Obj.SymKind.object),
    -- .bss alignment advances the implicit size
    eq "bss: align then label" (fun _ => onOk (sym? · "x")
      (asm #[.section .bss, .data (.zero 3), .align 8, .label "x"]))
      (symE (some 3) 8 0 Obj.SymBind.local Obj.SymKind.notype),
    -- data relocations: abs64 and abs32 with addends
    eq "data: abs64 and abs32 relocations" (fun _ => onOk (fun o => (ssize o 1, srel o 1))
      (asm #[.section .data, .data (.addr "ext" 8 8), .data (.addr "ext" 0 4)]))
      (some (12, #[(0, Obj.RelocType.abs64, "ext", 8), (8, Obj.RelocType.abs32, "ext", 0)])),
    -- .text alignment pads with NOPs
    eq "align: text pads with nop" (fun _ => onOk (fun o => (sdata o 0, salign o 0))
      (asm #[.instr .ret, .align 4]))
      (some (bs [0xc3, 0x90, 0x90, 0x90], 4))
  ]

end Tests.Unit.Impl.W2_ASSEMBLE

/-
  C23.Asm.Types — LOCKED shared contract of the assembler tasks (Leader-owned).
  Encoded instruction = bytes + fixups (relocations relative to the instruction start).
-/
import C23.Core.X86
import C23.Core.Obj

namespace C23.Asm

/-- A field inside an encoded instruction that must be patched with a symbol-relative value.
    Semantics are those of the ELF relocation `kind` applied at `offset` (from the start of the
    instruction): e.g. `pc32` with `addend = -4` for a rel32 that is the last 4 bytes. -/
structure Fixup where
  offset : Nat
  kind : Obj.RelocType
  sym : String
  addend : Int
  deriving Repr, BEq, Inhabited, DecidableEq

structure Enc where
  bytes : Array UInt8
  fixups : List Fixup := []
  deriving Repr, BEq, Inhabited

end C23.Asm

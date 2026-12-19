/-
  C23.Asm.Encode — LOCKED (Leader-owned): encoder dispatch.
-/
import C23.Asm.EncodeInt
import C23.Asm.EncodeSSE

namespace C23.Asm
open C23.X86

def encode (i : Instr) : CResult Enc :=
  match i with
  | .sse .. | .cvt .. | .x87 .. => encodeSse i
  -- phase 2 pseudo-instructions have no encoding
  | .asmUses .. | .asmDefs .. | .dbgLoc .. | .cfi .. => .ok { bytes := #[] }
  | _ => encodeInt i

end C23.Asm

/-
  C23.Asm.Decode — x86-64 disassembler for the instruction subset representable by `X86.Instr`.
  Written independently from the encoder (cross-validation), following the Intel SDM.

  OWNER: task W2-DECODE.
-/
import C23.Asm.Decode.Bytes

namespace C23.Asm
open C23.X86

/-- AT&T branch-target label for relative displacement `d`. -/
def relTarget (d : Int) : String := ".L" ++ toString d

/-- ALU op from the group-1 `/digit` (inverse of `aluNum`). -/
def aluOfDigit : Nat → Option AluOp
  | 0 => some .add | 1 => some .or | 2 => some .adc | 3 => some .sbb
  | 4 => some .and | 5 => some .sub | 6 => some .xor | 7 => some .cmp
  | _ => none

/-- Shift/rotate op from the group-2 `/digit` (inverse of `shiftNum`). -/
def shiftOfDigit : Nat → Option ShiftOp
  | 0 => some .rol | 1 => some .ror | 4 => some .shl | 5 => some .shr | 7 => some .sar
  | _ => none

/-- Group-3 unary op from the `/digit` (inverse of `unaryNum`). -/
def unaryOfDigit : Nat → Option UnaryOp
  | 2 => some .not | 3 => some .neg | 4 => some .mul
  | 5 => some .imul | 6 => some .div | 7 => some .idiv
  | _ => none

/-- Condition code from the 4-bit field (inverse of `Cond.num`). -/
def condOfDigit : Nat → Option Cond
  | 0 => some .o | 1 => some .no | 2 => some .b | 3 => some .ae
  | 4 => some .e | 5 => some .ne | 6 => some .be | 7 => some .a
  | 8 => some .s | 9 => some .ns | 10 => some .p | 11 => some .np
  | 12 => some .l | 13 => some .ge | 14 => some .le | 15 => some .g
  | _ => none

/-- Operand width from the prefixes; `b8` selects the byte form. -/
def opWidth (pf : DecPfx) (b8 : Bool) : Width :=
  if b8 then .w8
  else if pf.osize then .w16
  else if pf.rexW then .w64
  else .w32

/-- Register operand of width `w` from register number `r`; byte registers 4–7 without REX
    are ah/ch/dh/bh and not representable in `Reg`. -/
def regOpnd (w : Width) (pf : DecPfx) (r : Nat) : Option Opnd := do
  if w == .w8 && r ≥ 4 && r ≤ 7 && pf.rex.isNone then none
  else pure (.reg (.phys (Reg.all.getD r .rax)))

/-- Operand (register or memory) of width `w` from a decoded r/m. -/
def rmOpnd (w : Width) (pf : DecPfx) : RM → Option Opnd
  | .reg n => regOpnd w pf n
  | .mem m => some (.mem m)

/-- XMM register operand from number `r` (0..15). -/
def xmmOpnd (r : Nat) : Option Opnd := do
  if r ≥ 16 then none else pure (.xmm (.phys r))

/-- Decode the ModRM byte at `p+1` and continue with `k (reg, rm, modrm length)`. -/
def withRM (bs : Array UInt8) (p : Nat) (pf : DecPfx)
    (k : Nat → RM → Nat → Option (Instr × Nat)) : Option (Instr × Nat) :=
  match decModRM bs (p + 1) pf with
  | some (r, rm, ml) => k r rm ml
  | none => none

/-- Decode an x87 FPU instruction (opcodes D8-DF). -/
def decodeX87 (bs : Array UInt8) (p : Nat) (pf : DecPfx) : Option (Instr × Nat) :=
  let op := (dByte bs p).toNat
  let md := (dByte bs (p + 1)).toNat / 64
  match decModRM bs (p + 1) pf with
  | none => none
  | some (reg, rmv, ml) =>
    let memOf : Option Mem := match rmv with | .mem m => some m | _ => none
    if md = 3 then
      -- register forms (mod = 3): rm selects the stack index
      let i := match rmv with | .reg n => n | _ => 0
      match op, reg with
      | 0xD9, 0 => some (.x87 (.fldSt i), 2)
      | 0xDD, 3 => some (.x87 (.fstpSt i), 2)
      | 0xD9, 1 => some (.x87 (.fxch i), 2)
      | 0xD9, 4 => match i with | 0 => some (.x87 .fchs, 2) | 1 => some (.x87 .fabs, 2) | _ => none
      | 0xD9, 5 => match i with | 0 => some (.x87 .fld1, 2) | 6 => some (.x87 .fldz, 2) | _ => none
      | 0xDE, 0 => some (.x87 .faddp, 2)
      | 0xDE, 1 => some (.x87 .fmulp, 2)
      | 0xDE, 4 => some (.x87 .fsubp, 2)
      | 0xDE, 5 => some (.x87 .fsubrp, 2)
      | 0xDE, 6 => some (.x87 .fdivp, 2)
      | 0xDE, 7 => some (.x87 .fdivrp, 2)
      | 0xDF, 5 => some (.x87 (.fucomip i), 2)
      | _, _ => none
    else
      -- memory forms: reg field selects the operation
      match memOf with
      | none => none
      | some m =>
        match op, reg with
        | 0xD9, 0 => some (.x87 (.fldMem 4 m), 2)
        
        | 0xD9, 3 => some (.x87 (.fstpMem 4 m), 2)
        | 0xD9, 5 => some (.x87 (.fldcw m), 2)
        | 0xD9, 7 => some (.x87 (.fnstcw m), 2)
        | 0xDD, 0 => some (.x87 (.fldMem 8 m), 2)
        | 0xDD, 1 => some (.x87 (.fisttpMem 8 m), 2)
        | 0xDD, 2 => some (.x87 (.fstpMem 8 m), 2)
        | 0xDD, 3 => some (.x87 (.fstpMem 8 m), 2)
        | 0xDB, 0 => some (.x87 (.fildMem 4 m), 2)
        | 0xDB, 1 => some (.x87 (.fisttpMem 4 m), 2)
        | 0xDB, 3 => some (.x87 (.fistpMem 4 m), 2)
        | 0xDB, 5 => some (.x87 (.fldMem 10 m), 2)
        | 0xDF, 0 => some (.x87 (.fildMem 2 m), 2)
        | 0xDF, 1 => some (.x87 (.fisttpMem 2 m), 2)
        | 0xDF, 3 => some (.x87 (.fistpMem 2 m), 2)
        | 0xDF, 5 => some (.x87 (.fildMem 8 m), 2)
        | 0xDF, 7 => some (.x87 (.fstpMem 8 m), 2)
        | _, _ => none

/-- SSE op from a two-byte opcode, selected by the mandatory prefix (none/F3/F2/66). -/
def sseByPfx (pf : DecPfx) (noPfx f3 f2 p66 : SseOp) : SseOp :=
  if pf.rep == some 0xF3 then f3
  else if pf.rep == some 0xF2 then f2
  else if pf.osize then p66
  else noPfx

/-- Decode a two-byte (0x0F) opcode at `p` (prefixes already consumed). -/
def decodeOp2 (bs : Array UInt8) (p : Nat) (pf : DecPfx) : Option (Instr × Nat) :=
  let op := (dByte bs (p+1)).toNat
  let w : Width := opWidth pf false
  match decModRM bs (p + 2) pf with
  | none => none
  | some (reg, rmv, ml) =>
    let rmO (ww : Width) : Option Opnd := rmOpnd ww pf rmv
    let gO (ww : Width) : Option Opnd := regOpnd ww pf reg
    let gG (ww : Width) : Option GPR := match gO ww with | some (.reg g) => some g | _ => none
    let xO (r : Nat) : Option Opnd := xmmOpnd r
    -- SSE r/m operand: XMM register (mod=3) or memory
    let xSrc : Option Opnd := match rmv with
      | .reg n => xO n
      | .mem m => some (.mem m)
    if op = 0x05 then some (.syscall, 2)
    else if op = 0x0B then some (.ud2, 2)
    else if op = 0x1F then some (.nop, 2 + ml)
    else if op = 0x63 then
      match gG w, rmO w with
      | some g, some s => some (.movsx .w64 .w32 g s, 2 + ml)
      | _, _ => none
    else if op = 0xAF then
      match gG w, rmO w with
      | some g, some s => some (.imul2 w g s, 2 + ml)
      | _, _ => none
    else if op = 0xB6 then
      match gG w, rmO Width.w8 with
      | some g, some s => some (.movzx w .w8 g s, 2 + ml)
      | _, _ => none
    else if op = 0xB7 then
      match gG w, rmO Width.w16 with
      | some g, some s => some (.movzx w .w16 g s, 2 + ml)
      | _, _ => none
    else if op = 0xBE then
      match gG w, rmO Width.w8 with
      | some g, some s => some (.movsx w .w8 g s, 2 + ml)
      | _, _ => none
    else if op = 0xBF then
      match gG w, rmO Width.w16 with
      | some g, some s => some (.movsx w .w16 g s, 2 + ml)
      | _, _ => none
    else if 0x80 <= op && op <= 0x8F then
      match condOfDigit (op - 0x80) with
      | some c => some (.jcc c (relTarget (dSLE bs (p + 2) 4)), 6)
      | none => none
    else if 0x90 <= op && op <= 0x9F then
      match condOfDigit (op - 0x90), rmO Width.w8 with
      | some c, some d => some (.setcc c d, 2 + ml)
      | _, _ => none
    else if 0x40 <= op && op <= 0x4F then
      match condOfDigit (op - 0x40), gG w, rmO w with
      | some c, some g, some s => some (.cmov c w g s, 2 + ml)
      | _, _, _ => none
    else if op = 0x10 then
      match xO reg, xSrc with
      | some d, some s => some (.sse (sseByPfx pf .movss .movss .movsd .movss) d s, 2 + ml)
      | _, _ => none
    else if op = 0x11 then
      match xSrc, xO reg with
      | some d, some s => some (.sse (sseByPfx pf .movss .movss .movsd .movss) d s, 2 + ml)
      | _, _ => none
    else if op = 0x28 then
      let sop : SseOp := if pf.osize then .movapd else .movaps
      match xO reg, xSrc with
      | some d, some s => some (.sse sop d s, 2 + ml)
      | _, _ => none
    else if op = 0x29 then
      let sop : SseOp := if pf.osize then .movapd else .movaps
      match xSrc, xO reg with
      | some d, some s => some (.sse sop d s, 2 + ml)
      | _, _ => none
    else if op = 0x2A then
      -- cvtsi2ss/sd: xmm <- r/m (int)
      match rmO w with
      | some ss =>
        some (.cvt (if pf.rep == some 0xF2 then CvtOp.cvtsi2sd else CvtOp.cvtsi2ss)
          (if pf.rexW then Width.w64 else Width.w32) (xO reg).get! ss, 2 + ml)
      | none => none
    else if op = 0x2C then
      -- cvttss2si: r <- xmm/m (truncate)
      match xSrc with
      | some ss =>
        match gG w with
        | some dd => some (.cvt (if pf.rep == some 0xF3 then CvtOp.cvttss2si else CvtOp.cvttsd2si)
          (if pf.rexW then Width.w64 else Width.w32) (.reg dd) ss, 2 + ml)
        | none => none
      | none => none
    else if op = 0x2E then
      match xO reg, xSrc with
      | some d, some s => some (.sse (if pf.osize then .ucomisd else .ucomiss) d s, 2 + ml)
      | _, _ => none
    else if op = 0x2F then
      match xO reg, xSrc with
      | some d, some s => some (.sse (if pf.osize then .comisd else .comiss) d s, 2 + ml)
      | _, _ => none
    else if op = 0x51 then
      match xO reg, xSrc with
      | some d, some s => some (.sse (sseByPfx pf .sqrtss .sqrtss .sqrtsd .sqrtsd) d s, 2 + ml)
      | _, _ => none
    else if op = 0x54 then
      match xO reg, xSrc with
      | some d, some s => some (.sse (if pf.osize then .andpd else .andps) d s, 2 + ml)
      | _, _ => none
    else if op = 0x55 then
      match xO reg, xSrc with
      | some d, some s => some (.sse (if pf.osize then .andnpd else .andnps) d s, 2 + ml)
      | _, _ => none
    else if op = 0x56 then
      match xO reg, xSrc with
      | some d, some s => some (.sse (if pf.osize then .orpd else .orps) d s, 2 + ml)
      | _, _ => none
    else if op = 0x57 then
      match xO reg, xSrc with
      | some d, some s => some (.sse (if pf.osize then .xorpd else .xorps) d s, 2 + ml)
      | _, _ => none
    else if op = 0x5A then
      match xO reg, xSrc with
      | some d, some s => some (.sse (sseByPfx pf .cvtss2sd .cvtss2sd .cvtsd2ss .cvtsd2ss) d s, 2 + ml)
      | _, _ => none
    else if 0x58 <= op && op <= 0x5F then
      let ss : SseOp := match op with
        | 0x58 => .addss | 0x59 => .mulss | 0x5C => .subss | 0x5E => .divss
        | 0x5D => .minss | _ => .maxss
      let sd : SseOp := match op with
        | 0x58 => .addsd | 0x59 => .mulsd | 0x5C => .subsd | 0x5E => .divsd
        | 0x5D => .minsd | _ => .maxsd
      match xO reg, xSrc with
      | some d, some s => some (.sse (sseByPfx pf ss ss sd sd) d s, 2 + ml)
      | _, _ => none
    else if op = 0x6E then
      -- movd/movq r/m -> xmm (66 mandatory)
      if pf.osize then
        match xO reg, rmO w with
        | some dd, some ss => some (.sse (if pf.rexW then .movqToX else .movdToX) dd ss, 2 + ml)
        | _, _ => none
      else none
    else if op = 0x7E then
      if pf.rep == some 0xF3 then
        match xO reg, xSrc with
        | some dd, some ss => some (.sse .movqToX dd ss, 2 + ml)
        | _, _ => none
      else if pf.osize then
        -- movd/movq xmm -> r/m (66)
        match rmO w, xO reg with
        | some dd, some ss => some (.sse (if pf.rexW then .movqFromX else .movdFromX) dd ss, 2 + ml)
        | _, _ => none
      else none
    else if op = 0xD6 then
      -- movq xmm -> r/m (66 mandatory)
      if pf.osize then
        match xSrc, xO reg with
        | some dd, some ss => some (.sse .movqFromX dd ss, 2 + ml)
        | _, _ => none
      else none
    else if op = 0xB8 then
      if pf.rep == some 0xF3 then
        -- popcnt r, r/m (F3 0F B8): reg = dst, r/m = src
        match gG w, rmO w with
        | some g, some s => some (.popcnt w g s, 2 + ml)
        | _, _ => none
      else none
    else if op = 0xEF then
      if pf.osize then
        match xO reg, xSrc with
        | some d, some s => some (.sse .pxor d s, 2 + ml)
        | _, _ => none
      else none
    -- bsf/bsr: 0F BC/BD (reg = dst, r/m = src)
    else if op = 0xBC || op = 0xBD then
      match gG w, rmO w with
      | some g, some s => some (if op = 0xBC then .bsf w g s else .bsr w g s, 2 + ml)
      | _, _ => none
    -- fences: 0F AE /5 lfence, /6 mfence, /7 sfence
    else if op = 0xAE then
      match reg, rmv with
      | 5, .reg _ => some (.lfence, 2 + ml)
      | 6, .reg _ => some (.mfence, 2 + ml)
      | 7, .reg _ => some (.sfence, 2 + ml)
      | _, _ => none
    -- xadd: 0F C0/C1 (reg = src, r/m = dst)
    else if op = 0xC0 || op = 0xC1 then
      match rmO (if op = 0xC0 then Width.w8 else w), gG (if op = 0xC0 then Width.w8 else w) with
      | some d, some g => some (.xadd (if op = 0xC0 then Width.w8 else w) d g, 2 + ml)
      | _, _ => none
    -- cmpxchg: 0F B0/B1 (reg = src, r/m = dst)
    else if op = 0xB0 || op = 0xB1 then
      match rmO (if op = 0xB0 then Width.w8 else w), gG (if op = 0xB0 then Width.w8 else w) with
      | some d, some g => some (.cmpxchg (if op = 0xB0 then Width.w8 else w) d g, 2 + ml)
      | _, _ => none
    -- bswap: 0F C8+r (no modrm)
    else if 0xC8 <= op && op <= 0xCF then
      some (.bswap (if pf.rexW then Width.w64 else Width.w32)
        (.phys (Reg.all.getD (op % 8 + (if pf.rexB then 8 else 0)) .rax)), 2)
    else if op = 0x31 then some (.rdtsc, 2)
    else if op = 0xA2 then some (.cpuid, 2)
    else none

/-- Decode a one-byte opcode at `p` (prefixes already consumed).
    Returns the instruction and its length counted from the opcode byte. -/
def decodeOp1 (bs : Array UInt8) (p : Nat) (pf : DecPfx) : Option (Instr × Nat) :=
  let op := (dByte bs p).toNat
  let w : Width := opWidth pf false
  -- operand builders
  let gpr (n : Nat) : Option Opnd := regOpnd w pf n
  let gpr8 (n : Nat) : Option Opnd := regOpnd Width.w8 pf n
  let rm (r : RM) : Option Opnd := rmOpnd w pf r
  let rm8 (r : RM) : Option Opnd := rmOpnd Width.w8 pf r
  -- ALU <r/m, reg> (dst = r/m, src = reg) and <reg, r/m> (dst = reg, src = r/m)
  let aluMR (aop : AluOp) (ww : Width) : Option (Instr × Nat) :=
    withRM bs p pf fun reg rmv ml => do
      let src ← regOpnd ww pf reg
      let dst ← rmOpnd ww pf rmv
      pure (.alu aop ww dst src, 1 + ml)
  let aluRM (aop : AluOp) (ww : Width) : Option (Instr × Nat) :=
    withRM bs p pf fun reg rmv ml => do
      let dst ← regOpnd ww pf reg
      let src ← rmOpnd ww pf rmv
      pure (.alu aop ww dst src, 1 + ml)
  -- group-1 immediates: 80 (byte), 81 (imm32), 83 (sign-extended imm8)
  let aluImm (ww : Width) (signed : Bool) (ilen : Nat) : Option (Instr × Nat) :=
    withRM bs p pf fun reg rmv ml => do
      if reg ≥ 8 then none
      else
        let some aop := aluOfDigit reg | none
        let v := if signed then dSLE bs (p + 1 + ml) ilen else dLE bs (p + 1 + ml) ilen
        let some dst := rmOpnd ww pf rmv | none
        pure (.alu aop ww dst (.imm v), 1 + ilen + ml)
  -- mov r/m, r (0x88/89), r, r/m (0x8A/8B); test r/m, r (0x84/85); lea (0x8D)
  let movMR (ww : Width) : Option (Instr × Nat) :=
    withRM bs p pf fun g rmv ml => do
      let dst ← rmOpnd ww pf rmv
      let src ← regOpnd ww pf g
      pure (.mov ww dst src, 1 + ml)
  let movRM (ww : Width) : Option (Instr × Nat) :=
    withRM bs p pf fun g rmv ml => do
      let dst ← regOpnd ww pf g
      let src ← rmOpnd ww pf rmv
      pure (.mov ww dst src, 1 + ml)
  let testMR (ww : Width) : Option (Instr × Nat) :=
    withRM bs p pf fun g rmv ml => do
      let a ← rmOpnd ww pf rmv
      let b ← regOpnd ww pf g
      pure (.test ww a b, 1 + ml)
  let leaI : Option (Instr × Nat) :=
    withRM bs p pf fun g rmv ml => do
      match rmv with
      | .mem m => pure (.lea .w64 (.phys (Reg.all.getD g .rax)) m, 1 + ml)
      | _ => none
  -- dispatch: ALU group (0x00-0x3F), mov (0x88-0x8B), test (0x84/85), lea (0x8D)
  if op ≤ 0x3F && op % 8 ≤ 3 && op ≠ 0x0F then
    match aluOfDigit (op / 8), op % 8 with
    | some aop, 0 => aluMR aop .w8
    | some aop, 1 => aluMR aop w
    | some aop, 2 => aluRM aop .w8
    | some aop, 3 => aluRM aop w
    | _, _ => none
  else if op = 0x88 then movMR .w8
  else if op = 0x89 then movMR w
  else if op = 0x8A then movRM .w8
  else if op = 0x8B then movRM w
  else if op = 0x84 then testMR .w8
  else if op = 0x85 then testMR w
  else if op = 0x8D then leaI
  -- xchg r/m, r: 86 (byte) / 87 (wider); reg = src, r/m = dst
  else if op = 0x86 || op = 0x87 then
    withRM bs p pf fun reg rmv ml => do
      let ww : Width := if op = 0x86 then Width.w8 else w
      match rmOpnd ww pf rmv, regOpnd ww pf reg with
      | some d, some (.reg g') => pure (.xchg ww d g', 1 + ml)
      | _, _ => none
  -- accumulator ALU: 04+8n ib / 05+8n id (sign-extended)
  else if op = 0x04 then some (.alu .add .w8 (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 1)), 2)
  else if op = 0x05 then some (.alu .add w (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 4)), 5)
  else if op = 0x0C then some (.alu .or .w8 (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 1)), 2)
  else if op = 0x0D then some (.alu .or w (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 4)), 5)
  else if op = 0x14 then some (.alu .adc .w8 (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 1)), 2)
  else if op = 0x15 then some (.alu .adc w (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 4)), 5)
  else if op = 0x1C then some (.alu .sbb .w8 (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 1)), 2)
  else if op = 0x1D then some (.alu .sbb w (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 4)), 5)
  else if op = 0x24 then some (.alu .and .w8 (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 1)), 2)
  else if op = 0x25 then some (.alu .and w (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 4)), 5)
  else if op = 0x2C then some (.alu .sub .w8 (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 1)), 2)
  else if op = 0x2D then some (.alu .sub w (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 4)), 5)
  else if op = 0x34 then some (.alu .xor .w8 (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 1)), 2)
  else if op = 0x35 then some (.alu .xor w (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 4)), 5)
  else if op = 0x3C then some (.alu .cmp .w8 (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 1)), 2)
  else if op = 0x3D then some (.alu .cmp w (.reg (.phys .rax)) (.imm (dSLE bs (p+1) 4)), 5)
  -- group-1 ALU imm: 80 (byte), 81 (imm32), 83 (sign-extended imm8)
  else if op = 0x80 then aluImm .w8 false 1
  else if op = 0x81 then aluImm w false 4
  else if op = 0x83 then aluImm w true 1
  -- mov reg, imm: B0+r ib (byte), B8+r id (wider), B8+REX.W io (movabs)
  else if 0xB8 <= op && op <= 0xBF && pf.rexW then
    some (.movabs (.phys (Reg.all.getD (op % 8 + (if pf.rexB then 8 else 0)) .rax)) (dSLE bs (p+1) 8), 9)
  else if 0xB8 <= op && op <= 0xBF then
    let ilen : Nat := match w with | .w16 => 2 | _ => 4
    some (.mov w (.reg (.phys (Reg.all.getD (op % 8 + (if pf.rexB then 8 else 0)) .rax))) (.imm (dSLE bs (p+1) ilen)), 1 + ilen)
  else if 0xB0 <= op && op <= 0xB7 then
    some (.mov .w8 (.reg (.phys (Reg.all.getD (op % 8 + (if pf.rexB then 8 else 0)) .rax))) (.imm (dSLE bs (p+1) 1)), 2)
  -- push/pop reg: 50+r / 58+r
  else if 0x50 <= op && op <= 0x57 then
    some (.push (.reg (.phys (Reg.all.getD (op - 0x50 + (if pf.rexB then 8 else 0)) .rax))), 1)
  else if 0x58 <= op && op <= 0x5F then some (.pop (.reg (.phys (Reg.all.getD (op - 0x58 + (if pf.rexB then 8 else 0)) .rax))), 1)
  else if op = 0x90 && pf.rep == some 0xF3 then some (.pause, 1)
  else if op = 0x90 then some (.nop, 1)
  else if op = 0xF4 then some (.hlt, 1)
  else if op = 0xCC then some (.int3, 1)
  -- group 2 shifts: C0/C1 imm8, D0/D1 by 1, D2/D3 by %cl
  else if op = 0xC0 || op = 0xD0 || op = 0xD2 then
    withRM bs p pf fun reg rmv ml => do
      if reg >= 8 then none
      else
        let some sop := shiftOfDigit reg | none
        let cnt : Option Nat := if op = 0xC0 then some ((dByte bs (p+1+ml)).toNat) else some 1
        let ilen : Nat := if op = 0xC0 then 1 else 0
        let some dst := rmOpnd Width.w8 pf rmv | none
        pure (.shift sop Width.w8 dst cnt, 1 + ml + ilen)
  else if op = 0xC1 || op = 0xD1 || op = 0xD3 then
    withRM bs p pf fun reg rmv ml => do
      if reg >= 8 then none
      else
        let some sop := shiftOfDigit reg | none
        let cnt : Option Nat := if op = 0xC1 then some ((dByte bs (p+1+ml)).toNat) else if op = 0xD1 then some 1 else none
        let ilen : Nat := if op = 0xC1 then 1 else 0
        let some dst := rmOpnd w pf rmv | none
        pure (.shift sop w dst cnt, 1 + ml + ilen)
  -- group 3 unary: F6/F7 (F6 is byte width); reg 0/1 = test imm
  else if op = 0xF6 || op = 0xF7 then
    withRM bs p pf fun reg rmv ml => do
      let ww : Width := if op = 0xF6 then Width.w8 else w
      if reg = 0 || reg = 1 then
        let ilen : Nat := if op = 0xF6 then 1 else 4
        let some dst := rmOpnd ww pf rmv | none
        pure (.test ww dst (.imm (dSLE bs (p+1+ml) ilen)), 1 + ml + ilen)
      else if reg >= 2 then
        let some uop := unaryOfDigit reg | none
        let some dst := rmOpnd ww pf rmv | none
        pure (.unary uop ww dst, 1 + ml)
      else none
  -- test acc, imm: A8 (byte, zero-ext) / A9 (w)
  else if op = 0xA8 then some (.test Width.w8 (.reg (.phys .rax)) (.imm (dLE bs (p+1) 1)), 2)
  else if op = 0xA9 then
    (if pf.osize then some (.test .w16 (.reg (.phys .rax)) (.imm (dLE bs (p+1) 2)), 3)
     else some (.test w (.reg (.phys .rax)) (.imm (dLE bs (p+1) 4)), 5))
  -- mov r/m, imm: C6 (byte) / C7 (wider)
  else if op = 0xC6 then
    withRM bs p pf fun reg rmv ml => do
      if reg != 0 then none
      else
        let some dst := rmOpnd Width.w8 pf rmv | none
        pure (.mov Width.w8 dst (.imm (dSLE bs (p+1+ml) 1)), 1 + ml + 1)
  else if op = 0xC7 then
    withRM bs p pf fun reg rmv ml => do
      if reg != 0 then none
      else
        let some dst := rmOpnd w pf rmv | none
        pure (.mov w dst (.imm (dSLE bs (p+1+ml) 4)), 1 + ml + 4)
  -- push imm: 6A ib / 68 id
  else if op = 0x6A then some (.push (.imm (dSLE bs (p+1) 1)), 2)
  else if op = 0x68 then some (.push (.imm (dSLE bs (p+1) 4)), 5)
  -- call/jmp rel32
  else if op = 0xE8 then some (.call (.sym (relTarget (dSLE bs (p+1) 4))), 5)
  else if op = 0xE9 then some (.jmp (.sym (relTarget (dSLE bs (p+1) 4))), 5)
  else if op = 0x99 then some (.cdq w, 1)
  else if op = 0x98 then (if pf.rexW then some (.cltq, 1) else none)
  -- ret / leave
  else if op = 0xC3 then some (.ret, 1)
  else if op = 0xC9 then some (.leave, 1)
  -- rep movs/stos (F3 prefix consumed by parsePfx)
  else if op = 0xA4 && pf.rep == some 0xF3 then some (.repMovsb, 1)
  else if op = 0xAA && pf.rep == some 0xF3 then some (.repStosb, 1)
  -- x87 group
  else if 0xD8 <= op && op <= 0xDF then decodeX87 bs p pf
  -- FF: inc/dec/call-ind/jmp-ind/push r/m
  else if op = 0xFF then
    withRM bs p pf fun reg rmv ml => do
      if reg = 0 || reg = 1 then
        let some dst := rmOpnd w pf rmv | none
        some (.unary (if reg = 0 then .inc else .dec) w dst, 1 + ml)
      else if reg = 2 then
        let some dst := rmOpnd w pf rmv | none
        some (.call (.ind dst), 1 + ml)
      else if reg = 4 then
        let some dst := rmOpnd w pf rmv | none
        some (.jmp (.ind dst), 1 + ml)
      else if reg = 6 then
        let some dst := rmOpnd w pf rmv | none
        some (.push dst, 1)
      else none
  -- 8F /0: pop r/m
  else if op = 0x8F then
    withRM bs p pf fun reg rmv ml => do
      if reg != 0 then none
      else
        let some dst := rmOpnd w pf rmv | none
        pure (.pop dst, 1 + ml)
  -- 63: movslq (movsxd)
  else if op = 0x63 then
    withRM bs p pf fun reg rmv ml => do
      let dstG := match regOpnd w pf reg with
        | some (.reg g) => some g
        | _ => none
      let some dst := dstG | none
      let some src := rmOpnd w pf rmv | none
      pure (.movsx .w64 .w32 dst src, 1 + ml)
  -- 0F-free imul r, r/m, imm (69/6B)
  else if op = 0x69 || op = 0x6B then
    withRM bs p pf fun reg rmv ml => do
      let dstG := match regOpnd w pf reg with
        | some (.reg g) => some g
        | _ => none
      let some dst := dstG | none
      let some src := rmOpnd w pf rmv | none
      let ilen : Nat := if op = 0x69 then 4 else 1
      pure (.imul3 w dst src (dSLE bs (p+1+ml) ilen), 1 + ml + ilen)
  else none

/-- Top-level decode: parse prefixes, dispatch on the opcode. -/
def decode (bs : Array UInt8) (off : Nat) : Option (Instr × Nat) :=
  let (p, pf) := parsePfx bs off
  let op := (dByte bs p).toNat
  let inner : Option (Instr × Nat) :=
    if op = 0x0F then
      match decodeOp2 bs p pf with
      | some (i, n) => some (i, n + (p - off))
      | none => none
    else
      match decodeOp1 bs p pf with
      | some (i, n) => some (i, n + (p - off))
      | none => none
  match inner with
  | some (i, n) => some (if pf.lock then (.lock i, n) else (i, n))
  | none => none

end C23.Asm

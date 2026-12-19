/-
  C23.Proofs.W5Encint — Wave 5 proof reinforcement (task W5-PF-ENCINT).

  All statements are about the definitions of `C23/Asm/EncodeInt.lean` themselves
  (`fitsI8`, `fitsI32`, `modrmReg`, `encodeInt`), never about a rewritten copy:

  1.  `fitsI8_iff`          — `fitsI8` is exactly the interval `[-128, 127]`
  2.  `fitsI8_outside`      — outside that interval `fitsI8` is `false`
  3.  `fitsI32_iff`         — `fitsI32` is exactly the interval `[-2^31, 2^31-1]`
  4.  `fitsI8_imp_fitsI32`  — every imm8 value is also a valid imm32 value
  5.  `fitsI32_not_fitsI8`  — the imm8 window is a strict sub-window of imm32
  6.  `modrm_rexB_eq`       — the REX.B bit is exactly `rm.num / 8`
  7.  `modrm_byte_range`    — the ModRM byte lies in `[0xC0, 0xFF]` (mod = 3, register-direct)
  8.  `modrm_fields`        — reg / r/m fields are `regField % 8` / `rm.num % 8`
  9.  `push_imm8_eq`        — `push $imm8` is `0x6A` + one little-endian byte
 10.  `push_imm8_shape`     — its byte payload is exactly 2 bytes, no fixups
 11.  `mov_imm64_eq`        — `mov $imm64, %r64` is REX.W(+B), `0xB8+r`, 8 immediate bytes
-/
import C23.Asm.EncodeInt

namespace C23.Proofs

open C23.Asm C23.X86 C23.Obj

private theorem u8_toNat (x : Nat) : (UInt8.ofNat x).toNat = x % 256 := rfl

@[simp] private theorem pure_eq_ok {α β} (x : α) : (pure x : Except β α) = Except.ok x := rfl

/-! ## Helper lemmas about register numbers -/

/-- Every hardware register number is at most 15. -/
theorem reg_num_le_15 (r : Reg) : r.num ≤ 15 := by
  cases r <;> simp [Reg.num]

/-! ## The interval predicates -/

/-- `fitsI8` holds exactly on `[-128, 127]`. -/
theorem fitsI8_iff (v : Int) : fitsI8 v = true ↔ -128 ≤ v ∧ v ≤ 127 := by
  simp [fitsI8, Bool.and_eq_true]

/-- `fitsI32` holds exactly on `[-2^31, 2^31 - 1]`. -/
theorem fitsI32_iff (v : Int) : fitsI32 v = true ↔ -2147483648 ≤ v ∧ v ≤ 2147483647 := by
  simp [fitsI32, Bool.and_eq_true]

/-- `fitsI8` rejects everything outside `[-128, 127]`. -/
theorem fitsI8_outside (v : Int) (h : v < -128 ∨ v > 127) : fitsI8 v = false := by
  simp [fitsI8, Bool.and_eq_true]
  omega

/-- Every imm8 value is also a valid imm32 value. -/
theorem fitsI8_imp_fitsI32 (v : Int) (h : fitsI8 v = true) : fitsI32 v = true := by
  simp [fitsI8, fitsI32, Bool.and_eq_true] at h ⊢
  omega

/-- Values in `[128, 2^31-1]` fit imm32 but not imm8: the imm8 window is strict. -/
theorem fitsI32_not_fitsI8 (v : Int) (h : 128 ≤ v) (h2 : v ≤ 2147483647) :
    fitsI32 v = true ∧ fitsI8 v = false := by
  refine ⟨?_, ?_⟩
  · simp [fitsI32, Bool.and_eq_true]
    omega
  · simp [fitsI8, Bool.and_eq_true]
    omega

/-! ## ModRM for register-direct operands -/

/-- The REX.B bit of a register-direct ModRM is exactly the high bit of the register number. -/
theorem modrm_rexB_eq (rf : Nat) (rm : Reg) : (modrmReg rf rm).1 = rm.num / 8 := rfl

/-- The REX.B bit of a register-direct ModRM is 0 or 1 (register numbers are 0..15). -/
theorem modrm_rexB_le_1 (rf : Nat) (rm : Reg) : (modrmReg rf rm).1 ≤ 1 := by
  have h15 := reg_num_le_15 rm
  show rm.num / 8 ≤ 1
  omega

/-- The ModRM byte of a register-direct operand is `0xC0 + 8*(reg%8) + (rm%8)`. -/
theorem modrm_byte_eq (rf : Nat) (rm : Reg) :
    (modrmReg rf rm).2 = [UInt8.ofNat (0xC0 + (rf % 8) * 8 + rm.num % 8)] := rfl

/-- The ModRM byte stays inside `[0xC0, 0xFF]`. -/
theorem modrm_byte_range (rf : Nat) (rm : Reg) :
    (modrmReg rf rm).2.head!.toNat ≥ 0xC0 ∧ (modrmReg rf rm).2.head!.toNat ≤ 0xFF := by
  have hd : ∀ (x : UInt8), ([x] : List UInt8).head! = x := fun _ => rfl
  rw [modrm_byte_eq, hd, u8_toNat]
  have h1 : rf % 8 ≤ 7 := by omega
  have h2 : rm.num % 8 ≤ 7 := by omega
  omega

/-- The ModRM byte splits into mod = 3, reg = `regField % 8`, rm = `rm.num % 8`. -/
theorem modrm_fields (rf : Nat) (rm : Reg) :
    ((modrmReg rf rm).2.head!.toNat - 0xC0) / 8 = rf % 8
    ∧ (modrmReg rf rm).2.head!.toNat % 8 = rm.num % 8 := by
  have hd : ∀ (x : UInt8), ([x] : List UInt8).head! = x := fun _ => rfl
  rw [modrm_byte_eq, hd, u8_toNat]
  have h1 : rf % 8 ≤ 7 := by omega
  have h2 : rm.num % 8 ≤ 7 := by omega
  omega

/-! ## Representative instruction encodings -/

/-- The byte payload of a successful encoding (empty on failure). -/
def encBytes (r : CResult Enc) : Array UInt8 :=
  match r with | .ok e => e.bytes | .error _ => #[]

/-- The fixup list of a successful encoding (empty on failure). -/
def encRelocs (r : CResult Enc) : List Fixup :=
  match r with | .ok e => e.fixups | .error _ => []

set_option maxHeartbeats 1000000 in
/-- `push $imm8` (for every imm8 value) is the opcode byte `0x6A` followed by exactly one
    little-endian immediate byte. -/
theorem push_imm8_eq (v : Int) (h : fitsI8 v = true) :
    encodeInt (Instr.push (Opnd.imm v)) = Except.ok (mkEnc ([0x6A] ++ leI 1 v) none) := by
  rw [fitsI8_iff] at h
  simp [encodeInt, h, fitsI8]

theorem push_imm8_shape (v : Int) (h : fitsI8 v = true) :
    encBytes (encodeInt (Instr.push (Opnd.imm v)))
      = #[0x6A, UInt8.ofNat (Int.toNat (v % 256) % 256)]
    ∧ encRelocs (encodeInt (Instr.push (Opnd.imm v))) = [] := by
  have h1 := push_imm8_eq v h
  rw [h1]
  simp [mkEnc, leI, Obj.leBytesInt, Obj.leBytes, List.range_succ, List.range_zero,
    List.map_cons, List.map_nil, List.cons_append, List.append_nil, List.singleton_append]
  exact ⟨rfl, rfl⟩

/-- `leI n v` always produces exactly `n` little-endian bytes. -/
theorem leI_length (n : Nat) (v : Int) : (leI n v).length = n := by
  simp [leI, Obj.leBytesInt, Obj.leBytes]

/-- `mov $imm64, %r64` for an immediate that does not fit imm32: REX.W(+B) `0x48 + r/8`,
    opcode `0xB8 + r%8`, then the full 8-byte little-endian immediate (10 bytes total). -/
theorem mov_imm64_eq (r : Reg) (v : Int) (h : ¬ fitsI32 v) :
    encodeInt (Instr.mov .w64 (Opnd.reg (GPR.phys r)) (Opnd.imm v))
      = Except.ok (mkEnc ([UInt8.ofNat (0x48 + r.num / 8), UInt8.ofNat (0xB8 + r.num % 8)] ++ leI 8 v) none) := by
  have h2 : fitsI32 v = false := by
    simpa [fitsI32] using h
  have hw : (Width.w64 == Width.w64) = true := rfl
  simp [encodeInt, h2, physReg, Except.bind, Bind.bind, hw]

/-- Corollary: the 64-bit `mov` immediate form is 10 bytes long. -/
theorem mov_imm64_length (r : Reg) (v : Int) (h : ¬ fitsI32 v) :
    (encBytes (encodeInt (Instr.mov .w64 (Opnd.reg (GPR.phys r)) (Opnd.imm v)))).size = 10 := by
  have h1 := mov_imm64_eq r v h
  rw [h1]
  simp [mkEnc, encBytes, leI_length]

#print axioms reg_num_le_15
#print axioms fitsI8_iff
#print axioms fitsI32_iff
#print axioms fitsI8_outside
#print axioms fitsI8_imp_fitsI32
#print axioms fitsI32_not_fitsI8
#print axioms modrm_rexB_eq
#print axioms modrm_rexB_le_1
#print axioms modrm_byte_eq
#print axioms modrm_byte_range
#print axioms modrm_fields
#print axioms push_imm8_eq
#print axioms push_imm8_shape
#print axioms leI_length
#print axioms mov_imm64_eq
#print axioms mov_imm64_length

end C23.Proofs

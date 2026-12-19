/-
  C23.Proofs.W5Sse — Wave 5 proof reinforcement (task W5-PF-SSE).

  Every statement is about the definitions of `C23/Asm/EncodeSSE.lean` themselves:
  the xmm register-number gate and the scalar SSE encoder.
-/
import C23.Asm.EncodeSSE

namespace C23.Proofs

open C23.Asm C23.X86

@[simp] private theorem pure_eq_ok {α : Type} {β} (x : α) : (pure x : Except β α) = Except.ok x := rfl

theorem xmmNum_phys_ok (n : Nat) (h : n < 16) : xmmNum (XReg.phys n) = .ok n := by
  simp [xmmNum, h]

theorem xmmNum_phys_fail (n : Nat) (h : 16 ≤ n) (v : Nat) :
    xmmNum (XReg.phys n) ≠ .ok v := by
  intro hcon
  have h16 : ¬ (n < 16) := by omega
  simp [xmmNum, h16, fail] at hcon

theorem xmmNum_virt_fail (n v : Nat) : xmmNum (XReg.virt n) ≠ .ok v := by
  intro hcon
  simp [xmmNum, fail] at hcon

theorem sse_enc_low (opc : UInt8) (reg n : Nat) (hr : reg < 8) (hn : n < 8) :
    sseEnc none opc reg (Opnd.xmm (XReg.phys n))
      = .ok (mkEnc [0x0F, opc, UInt8.ofNat (0xC0 + reg * 8 + n)] none) := by
  have h16 : n < 16 := by omega
  have h8n : ¬ (8 ≤ n) := by omega
  have h8r : ¬ (8 ≤ reg) := by omega
  have hmr : reg % 8 = reg := by omega
  have hmn : n % 8 = n := by omega
  simp [xmmNum, sseEnc, h16, h8n, h8r, hmr, hmn, Except.bind, Bind.bind]

theorem sse_enc_rex (opc : UInt8) (reg n : Nat) (hr : reg < 8) (h8 : 8 ≤ n) (hn : n < 16) :
    sseEnc none opc reg (Opnd.xmm (XReg.phys n))
      = .ok (mkEnc [0x41, 0x0F, opc, UInt8.ofNat (0xC0 + reg * 8 + n % 8)] none) := by
  have h8r : ¬ (8 ≤ reg) := by omega
  have hmr : reg % 8 = reg := by omega
  simp [xmmNum, sseEnc, h8, h8r, hmr, hn, Except.bind, Bind.bind]


theorem sse_enc_virt_fail (pfx : Option UInt8) (opc : UInt8) (reg v : Nat) (e : Enc) :
    sseEnc pfx opc reg (Opnd.xmm (XReg.virt v)) ≠ .ok e := by
  intro hcon
  simp [xmmNum, sseEnc, fail, Except.bind, Bind.bind] at hcon


#print axioms xmmNum_phys_ok
#print axioms xmmNum_phys_fail
#print axioms xmmNum_virt_fail
#print axioms sse_enc_low
#print axioms sse_enc_rex
#print axioms sse_enc_virt_fail

end C23.Proofs

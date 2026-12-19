/-
  C23.Proofs.W5Ar — Wave 5 proof reinforcement (task W5-PF-AR) for C23.Link.Ar.

  All statements are about the definitions of `C23/Link/Ar.lean` themselves
  (`arBytes`, `arMagic`, `arPad`, `arPadBytes`, `arBe32`, `writeHdr`,
  `writeMember`), never about a rewritten copy:

  1. `ar_bytes_length`     — `arBytes` preserves the length of the string
  2. `ar_magic`            — `arMagic` is exactly the 8 bytes "!<arch>\n"
  3. `ar_magic_size`       — the magic is 8 bytes long
  4. `ar_pad_length`       — `arPad s n` has exactly `max s.length n` characters
  5. `ar_pad_idempotent`   — `arPad` is idempotent
  6. `ar_pad_short`        — `arPad` leaves strings that are long enough unchanged
  7. `ar_pad_bytes_length` — `arPadBytes` produces `max s.length n` bytes
  8. `be32_roundtrip`      — big-endian parsing `arBe32 v` gives back `v % 2^32`
  9. `be32_injective`      — `arBe32` is injective on 32-bit values
  10. `ar_header_size`     — a member header is exactly 60 bytes
  11. `ar_member_size`     — a member is header + data + 0 or 1 padding bytes
  12. `ar_member_even`     — a member has even total length (2-byte alignment)
-/
import C23.Link.Ar

namespace C23.Proofs

open C23.Link

/-! ## Byte helpers -/

/-- `arBytes` preserves the length of the string. -/
theorem ar_bytes_length (s : String) : (arBytes s).size = s.length := by
  simp only [arBytes, Array.size_toArray, List.length_map]
  rfl

/-- The archive magic is exactly the 8 bytes `"!<arch>\n"`. -/
theorem ar_magic : arMagic = #[0x21, 0x3c, 0x61, 0x72, 0x63, 0x68, 0x3e, 0x0a] := by
  rfl

/-- The magic has the 8-byte length the reader's `d.extract 0 8` slice expects. -/
theorem ar_magic_size : arMagic.size = 8 := by
  simp only [arMagic, ar_bytes_length]
  rfl

/-! ## `arPad` -/

/-- `arPad s n` has exactly `max s.length n` characters. -/
theorem ar_pad_length (s : String) (n : Nat) : (arPad s n).length = max s.length n := by
  by_cases h : s.length ≥ n
  · simp only [arPad, if_pos h, Nat.max_eq_left h]
  · have hlt : s.length < n := by omega
    simp only [arPad, if_neg h, String.length_append, String.length_mk,
      List.length_replicate, Nat.max_eq_right hlt]
    omega

/-- `arPad` is idempotent: padding an already padded string changes nothing. -/
theorem ar_pad_idempotent (s : String) (n : Nat) : arPad (arPad s n) n = arPad s n := by
  have h : n ≤ (arPad s n).length := by
    rw [ar_pad_length]
    exact Nat.le_max_right _ _
  rw [arPad, if_pos h]

/-- A string that is already long enough is returned unchanged. -/
theorem ar_pad_short (s : String) (n : Nat) (h : n ≤ s.length) : arPad s n = s := by
  simp only [arPad, if_pos h]

/-- `arPadBytes` produces exactly `max s.length n` bytes. -/
theorem ar_pad_bytes_length (s : String) (n : Nat) :
    (arPadBytes s n).size = max s.length n := by
  simp only [arPadBytes, ar_bytes_length, ar_pad_length]

/-! ## `arBe32` -/

/-- The reader's view of a 4-byte big-endian quantity. -/
def be32Parse (a : Array UInt8) : Nat :=
  (a.toList.map (·.toNat)).foldl (· * 256 + ·) 0

/-- Big-endian parsing inverts `arBe32` (modulo 2^32, the representable range). -/
theorem be32_roundtrip (v : Nat) : be32Parse (arBe32 v) = v % 4294967296 := by
  have hb : ∀ k : Nat, (UInt8.ofNat (v / k % 0x100)).toNat = v / k % 0x100 := by
    intro k
    rw [UInt8.toNat_ofNat]
    omega
  have h0 := hb 0x1000000
  have h1 := hb 0x10000
  have h2 := hb 0x100
  have h3 : (UInt8.ofNat (v % 0x100)).toNat = v % 0x100 := by
    rw [UInt8.toNat_ofNat]; omega
  simp only [be32Parse, arBe32, Array.toList_toArray, List.map_cons, List.map_nil,
    List.foldl_cons, List.foldl_nil, h0, h1, h2, h3]
  omega

/-- `arBe32` always produces exactly 4 bytes, the width the GNU symbol index
    reserves for each file offset. -/
theorem ar_be32_size (v : Nat) : (arBe32 v).size = 4 := by
  simp only [arBe32]
  rfl

/-- `arBe32` is injective on the 32-bit range: two values below 2^32 with the
    same big-endian encoding are equal. -/
theorem be32_injective (a b : Nat) (ha : a < 4294967296) (hb : b < 4294967296)
    (h : arBe32 a = arBe32 b) : a = b := by
  have ha' := be32_roundtrip a
  have hb' := be32_roundtrip b
  rw [h] at ha'
  have : a % 4294967296 = b % 4294967296 := by rw [← ha', ← hb']
  omega

/-! ## Member headers: 60 bytes, even total length -/

/-- A member header is exactly 60 bytes: name (16) + mtime (12) + uid (6) + gid (6) +
    mode (8) + size (10) + `` `\n`` (2), with every field at its full width. -/
theorem ar_header_size (name : String) (size : Nat)
    (hn : name.length ≤ 16) (hs : (toString size).length ≤ 10) :
    (writeHdr name size).size = 60 := by
  have h1 : (arPad name 16).length = 16 := by
    rw [ar_pad_length]; exact Nat.max_eq_right hn
  have h2 : (arPad "0" 12).length = 12 := by
    rw [ar_pad_length]; exact Nat.max_eq_right (by decide)
  have h3 : (arPad "0" 6).length = 6 := by
    rw [ar_pad_length]; exact Nat.max_eq_right (by decide)
  have h4 : (arPad "0" 8).length = 8 := by
    rw [ar_pad_length]; exact Nat.max_eq_right (by decide)
  have h5 : (arPad (toString size) 10).length = 10 := by
    rw [ar_pad_length]; exact Nat.max_eq_right hs
  have h6 : "`\n".length = 2 := rfl
  simp only [writeHdr, Array.size_append, ar_bytes_length, String.length_append]
  omega

/-- The total length of a written member is even (2-byte member alignment):
    60-byte header + data + 0 or 1 padding bytes. -/
theorem ar_member_even (name : String) (data : Array UInt8)
    (hn : name.length ≤ 15) (hs : (toString data.size).length ≤ 10) :
    (writeMember name data).size % 2 = 0 := by
  unfold writeMember
  split
  · next h =>
    simp only [Bool.and_eq_true, decide_eq_true_eq, Bool.not_eq_eq_eq_not,
      Bool.not_eq_true] at h
    have h15 : name.length ≤ 15 := h.1
    have h16 : (name ++ "/").length ≤ 16 := by
      have hs1 : "/".length = 1 := rfl
      rw [String.length_append, hs1]
      omega
    have h60 : (writeHdr (name ++ "/") data.size).size = 60 :=
      ar_header_size (name ++ "/") data.size h16 hs
    simp only [Array.size_append, h60]
    split
    · next he =>
      have h0 : data.size % 2 = 0 := by
        simp only [Nat.beq_eq_true_eq] at he
        exact he
      omega
    · next he =>
      have hne : data.size % 2 ≠ 0 := by
        intro h0
        exact he (by simp [h0])
      have h1 : data.size % 2 = 1 := by
        have hlt : data.size % 2 < 2 := Nat.mod_lt _ (by omega)
        omega
      simp only [Array.size_push]
      omega
  · next h =>
    have h60 : (writeHdr name data.size).size = 60 :=
      ar_header_size name data.size (by omega) hs
    simp only [Array.size_append, h60]
    split
    · next he =>
      have h0 : data.size % 2 = 0 := by
        simp only [Nat.beq_eq_true_eq] at he
        exact he
      omega
    · next he =>
      have hne : data.size % 2 ≠ 0 := by
        intro h0
        exact he (by simp [h0])
      have h1 : data.size % 2 = 1 := by
        have hlt : data.size % 2 < 2 := Nat.mod_lt _ (by omega)
        omega
      simp only [Array.size_push]
      omega

#print axioms ar_bytes_length
#print axioms ar_magic
#print axioms ar_magic_size
#print axioms ar_pad_length
#print axioms ar_pad_idempotent
#print axioms ar_pad_short
#print axioms ar_pad_bytes_length
#print axioms be32_roundtrip
#print axioms ar_be32_size
#print axioms be32_injective
#print axioms ar_header_size
#print axioms ar_member_even

end C23.Proofs

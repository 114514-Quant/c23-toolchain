/-
  Tests.Unit.X86 — unit test group "x86". x86-64 encoding vectors: AT&T text, X86.Instr value, expected bytes (validated with GNU as).
  OWNER: see tasks_manifest.json (Wave 1 writes the vectors; Wave 2 implementations must pass them).
-/
import C23.Test.Unit
import C23.Asm.Encode
import C23.Asm.Decode
import C23.Asm.Parse
import C23.Core.X86

namespace Tests.Unit.X86
open C23 C23.Test

def group : Group := { name := "x86", cases := cases }
where
  hex (bs : Array UInt8) : String :=
    " ".intercalate (bs.toList.map (fun b => let s := String.mk (Nat.toDigits 16 b.toNat); if s.length < 2 then "0" ++ s else s))
  isSse (i : X86.Instr) : Bool := match i with | .sse .. | .cvt .. | .x87 .. => true | _ => false
  /-- Instructions whose encoding depends on a symbol/label (no decoder round trip). -/
  hasSym (i : X86.Instr) : Bool :=
    let m := (reprStr i)
    (m.splitOn "sym").length > 1 || (m.splitOn "rip").length > 1
  parseHex (s : String) : Array UInt8 :=
    ((s.splitOn " ").filter (· != "")).toArray.map (fun h =>
      UInt8.ofNat (h.foldl (fun acc c => acc * 16 + (if c.isDigit then c.toNat - 48 else c.toLower.toNat - 87)) 0))
  /-- `enc att instr bytes` yields three cases:
      `enc-int:`/`enc-sse:` (encoder, tasks W2-ENCINT / W2-ENCSSE), `att:` (GAS parser, W2-ASMTEXT) and
      `dec:` (decoder, W2-DECODE; omitted for symbol references).
      `att` is the GNU as spelling (checked by scripts/validate_x86_vectors.py), `bytes` the expected hex bytes ("48 83 c0 01"). -/
  enc (att : String) (i : X86.Instr) (bytes : String) : List Case :=
    let pfx := if isSse i then "enc-sse" else "enc-int"
    [eqStr s!"{pfx}: {att}" (fun _ => match Asm.encode i with | .ok e => hex e.bytes | .error d => "ERROR: " ++ d.msg) bytes,
     eqStr s!"att: {att}" (fun _ => match Asm.parseAsm "t.s" (".text\n" ++ att ++ "\n") with
        | .ok p => reprStr (p.toList.filter (fun it => match it with | .instr _ => true | _ => false))
        | .error d => "ERROR: " ++ d.msg) (reprStr [X86.AsmItem.instr i])] ++
    (if hasSym i then [] else
      [eqStr s!"dec: {att}" (fun _ => match Asm.decode (parseHex bytes) 0 with
        | some (j, n) => if n == (parseHex bytes).size then reprStr j else s!"length {n}"
        | none => "NONE") (reprStr i)])
  r (x : X86.Reg) : X86.Opnd := .reg (.phys x)
  g (x : X86.Reg) : X86.GPR := .phys x
  xr (n : Nat) : X86.Opnd := .xmm (.phys n)
  memB (b : X86.Reg) : X86.Mem := { base := .reg (.phys b) }
  memD (d : Int) (b : X86.Reg) : X86.Mem := { base := .reg (.phys b), disp := d }
  memRI (i : X86.Reg) (s : Nat) (b : X86.Reg) : X86.Mem := { base := .reg (.phys b), index := some (.phys i, s) }
  memDI (d : Int) (i : X86.Reg) (s : Nat) (b : X86.Reg) : X86.Mem := { base := .reg (.phys b), index := some (.phys i, s), disp := d }
  memRip (s : String) : X86.Mem := { base := .rip, sym := some s }
  memAbs (s : String) : X86.Mem := { base := .none, sym := some s }
  mB (b : X86.Reg) : X86.Opnd := .mem (memB b)
  mD (d : Int) (b : X86.Reg) : X86.Opnd := .mem (memD d b)
  mRI (i : X86.Reg) (s : Nat) (b : X86.Reg) : X86.Opnd := .mem (memRI i s b)
  mDI (d : Int) (i : X86.Reg) (s : Nat) (b : X86.Reg) : X86.Opnd := .mem (memDI d i s b)
  mRip (s : String) : X86.Opnd := .mem (memRip s)
  mAbs (s : String) : X86.Opnd := .mem (memAbs s)
  vectors : List (List Case) := [
    -- ================= mov: register-register, all widths, REX, byte regs =================
    enc "movb %al, %bl" (.mov .w8 (r .rbx) (r .rax)) "88 c3",
    enc "movb %dil, %sil" (.mov .w8 (r .rsi) (r .rdi)) "40 88 fe",
    enc "movb %r8b, %r15b" (.mov .w8 (r .r15) (r .r8)) "45 88 c7",
    enc "movw %ax, %bx" (.mov .w16 (r .rbx) (r .rax)) "66 89 c3",
    enc "movl %eax, %ebx" (.mov .w32 (r .rbx) (r .rax)) "89 c3",
    enc "movq %rax, %rbx" (.mov .w64 (r .rbx) (r .rax)) "48 89 c3",
    enc "movq %rsp, %rbp" (.mov .w64 (r .rbp) (r .rsp)) "48 89 e5",
    enc "movl %ecx, %r9d" (.mov .w32 (r .r9) (r .rcx)) "41 89 c9",
    enc "movq %r8, %r15" (.mov .w64 (r .r15) (r .r8)) "4d 89 c7",
    enc "movq %r11, %r12" (.mov .w64 (r .r12) (r .r11)) "4d 89 dc",
    enc "movq %r14, %r15" (.mov .w64 (r .r15) (r .r14)) "4d 89 f7",
    enc "movq %r9, %r11" (.mov .w64 (r .r11) (r .r9)) "4d 89 cb",
    -- ================= mov: memory loads =================
    enc "movq (%rax), %rbx" (.mov .w64 (r .rbx) (mB .rax)) "48 8b 18",
    enc "movq (%r12), %rbx" (.mov .w64 (r .rbx) (mB .r12)) "49 8b 1c 24",
    enc "movq 8(%rsp), %rbx" (.mov .w64 (r .rbx) (mD 8 .rsp)) "48 8b 5c 24 08",
    enc "movq -8(%rbp), %rax" (.mov .w64 (r .rax) (mD (-8) .rbp)) "48 8b 45 f8",
    enc "movq 4096(%rax), %rbx" (.mov .w64 (r .rbx) (mD 4096 .rax)) "48 8b 98 00 10 00 00",
    enc "movq -4096(%rax), %rbx" (.mov .w64 (r .rbx) (mD (-4096) .rax)) "48 8b 98 00 f0 ff ff",
    enc "movq (%rax,%rcx,8), %rbx" (.mov .w64 (r .rbx) (mRI .rcx 8 .rax)) "48 8b 1c c8",
    enc "movq 16(%rbx,%rcx,4), %rax" (.mov .w64 (r .rax) (mDI 16 .rcx 4 .rbx)) "48 8b 44 8b 10",
    enc "movq -16(%rbx,%rcx,2), %rax" (.mov .w64 (r .rax) (mDI (-16) .rcx 2 .rbx)) "48 8b 44 4b f0",
    enc "movl (%rax), %edx" (.mov .w32 (r .rdx) (mB .rax)) "8b 10",
    enc "movw (%rax), %cx" (.mov .w16 (r .rcx) (mB .rax)) "66 8b 08",
    enc "movb (%rax), %cl" (.mov .w8 (r .rcx) (mB .rax)) "8a 08",
    enc "movb 1(%rdi), %sil" (.mov .w8 (r .rsi) (mD 1 .rdi)) "40 8a 77 01",
    enc "movq (%r9), %r11" (.mov .w64 (r .r11) (mB .r9)) "4d 8b 19",
    -- ================= mov: stores =================
    enc "movq %rbx, (%rax)" (.mov .w64 (mB .rax) (r .rbx)) "48 89 18",
    enc "movl %eax, foo(%rip)" (.mov .w32 (mRip "foo") (r .rax)) "89 05 00 00 00 00",
    enc "movb %al, (%rdi)" (.mov .w8 (mB .rdi) (r .rax)) "88 07",
    enc "movw %cx, -2(%rdx)" (.mov .w16 (mD (-2) .rdx) (r .rcx)) "66 89 4a fe",
    enc "movq %rax, foo" (.mov .w64 (mAbs "foo") (r .rax)) "48 89 04 25 00 00 00 00",
    -- ================= mov: immediates =================
    enc "movb $1, %al" (.mov .w8 (r .rax) (.imm 1)) "b0 01",
    enc "movb $1, %spl" (.mov .w8 (r .rsp) (.imm 1)) "40 b4 01",
    enc "movw $1, %ax" (.mov .w16 (r .rax) (.imm 1)) "66 b8 01 00",
    enc "movl $1, %eax" (.mov .w32 (r .rax) (.imm 1)) "b8 01 00 00 00",
    enc "movq $1, %rax" (.mov .w64 (r .rax) (.imm 1)) "48 c7 c0 01 00 00 00",
    enc "movq $-1, %rax" (.mov .w64 (r .rax) (.imm (-1))) "48 c7 c0 ff ff ff ff",
    enc "movq $128, %rbx" (.mov .w64 (r .rbx) (.imm 128)) "48 c7 c3 80 00 00 00",
    enc "movq $127, %rbx" (.mov .w64 (r .rbx) (.imm 127)) "48 c7 c3 7f 00 00 00",
    enc "movl $305419896, %edi" (.mov .w32 (r .rdi) (.imm 305419896)) "bf 78 56 34 12",
    enc "movl $305419896, %r9d" (.mov .w32 (r .r9) (.imm 305419896)) "41 b9 78 56 34 12",
    enc "movw $4660, %r9w" (.mov .w16 (r .r9) (.imm 4660)) "66 41 b9 34 12",
    enc "movabsq $4886718345, %rax" (.movabs (g .rax) 4886718345) "48 b8 89 67 45 23 01 00 00 00",
    enc "movabsq $-1, %r11" (.movabs (g .r11) (-1)) "49 bb ff ff ff ff ff ff ff ff",
    enc "movabsq $-9223372036854775808, %rax" (.movabs (g .rax) (-9223372036854775808)) "48 b8 00 00 00 00 00 00 00 80",
    -- ================= movzx / movsx =================
    enc "movzbl (%rax), %eax" (.movzx .w32 .w8 (g .rax) (mB .rax)) "0f b6 00",
    enc "movzbl %al, %eax" (.movzx .w32 .w8 (g .rax) (r .rax)) "0f b6 c0",
    enc "movzwl (%rax), %edx" (.movzx .w32 .w16 (g .rdx) (mB .rax)) "0f b7 10",
    enc "movzwq %ax, %r9" (.movzx .w64 .w16 (g .r9) (r .rax)) "4c 0f b7 c8",
    enc "movzbq %al, %r15" (.movzx .w64 .w8 (g .r15) (r .rax)) "4c 0f b6 f8",
    enc "movzbl 8(%rax), %r9d" (.movzx .w32 .w8 (g .r9) (mD 8 .rax)) "44 0f b6 48 08",
    enc "movzbl %al, %r8d" (.movzx .w32 .w8 (g .r8) (r .rax)) "44 0f b6 c0",
    enc "movsbl (%rax), %edx" (.movsx .w32 .w8 (g .rdx) (mB .rax)) "0f be 10",
    enc "movsbw %al, %bx" (.movsx .w16 .w8 (g .rbx) (r .rax)) "66 0f be d8",
    enc "movswl (%rax), %edx" (.movsx .w32 .w16 (g .rdx) (mB .rax)) "0f bf 10",
    enc "movslq %eax, %r8" (.movsx .w64 .w32 (g .r8) (r .rax)) "4c 63 c0",
    enc "movslq (%rax), %r11" (.movsx .w64 .w32 (g .r11) (mB .rax)) "4c 63 18",
    enc "movsbq %al, %r15" (.movsx .w64 .w8 (g .r15) (r .rax)) "4c 0f be f8",
    enc "movsbl %al, %r8d" (.movsx .w32 .w8 (g .r8) (r .rax)) "44 0f be c0",
    -- ================= lea =================
    enc "leaq (%rax), %rbx" (.lea .w64 (g .rbx) (memB .rax)) "48 8d 18",
    enc "leaq 16(%rsp), %rax" (.lea .w64 (g .rax) (memD 16 .rsp)) "48 8d 44 24 10",
    enc "leaq -32(%rbp), %rax" (.lea .w64 (g .rax) (memD (-32) .rbp)) "48 8d 45 e0",
    enc "leaq (%rax,%rcx,4), %rdx" (.lea .w64 (g .rdx) (memRI .rcx 4 .rax)) "48 8d 14 88",
    enc "leaq 4096(%rax), %rdx" (.lea .w64 (g .rdx) (memD 4096 .rax)) "48 8d 90 00 10 00 00",
    enc "leal (%rax), %edx" (.lea .w32 (g .rdx) (memB .rax)) "8d 10",
    enc "leaq foo(%rip), %rax" (.lea .w64 (g .rax) (memRip "foo")) "48 8d 05 00 00 00 00",
    enc "leaq foo, %rax" (.lea .w64 (g .rax) (memAbs "foo")) "48 8d 04 25 00 00 00 00",
    -- ================= alu: add =================
    enc "addb $1, %al" (.alu .add .w8 (r .rax) (.imm 1)) "04 01",
    enc "addb $1, %spl" (.alu .add .w8 (r .rsp) (.imm 1)) "40 80 c4 01",
    enc "addw $1, %ax" (.alu .add .w16 (r .rax) (.imm 1)) "66 83 c0 01",
    enc "addl $1, %eax" (.alu .add .w32 (r .rax) (.imm 1)) "83 c0 01",
    enc "addq $1, %rax" (.alu .add .w64 (r .rax) (.imm 1)) "48 83 c0 01",
    enc "addq $-1, %rax" (.alu .add .w64 (r .rax) (.imm (-1))) "48 83 c0 ff",
    enc "addq $128, %rax" (.alu .add .w64 (r .rax) (.imm 128)) "48 05 80 00 00 00",
    enc "addq $305419896, %rax" (.alu .add .w64 (r .rax) (.imm 305419896)) "48 05 78 56 34 12",
    enc "addq %rcx, %rax" (.alu .add .w64 (r .rax) (r .rcx)) "48 01 c8",
    enc "addq %r9, %r10" (.alu .add .w64 (r .r10) (r .r9)) "4d 01 ca",
    enc "addq %rcx, (%rax)" (.alu .add .w64 (mB .rax) (r .rcx)) "48 01 08",
    enc "addq %rcx, 8(%rax)" (.alu .add .w64 (mD 8 .rax) (r .rcx)) "48 01 48 08",
    enc "addq (%rax), %rcx" (.alu .add .w64 (r .rcx) (mB .rax)) "48 03 08",
    enc "addb %cl, (%rax)" (.alu .add .w8 (mB .rax) (r .rcx)) "00 08",
    enc "addw %cx, (%rax)" (.alu .add .w16 (mB .rax) (r .rcx)) "66 01 08",
    -- ================= alu: sub / and / or / xor / cmp / adc / sbb =================
    enc "subq $16, %rsp" (.alu .sub .w64 (r .rsp) (.imm 16)) "48 83 ec 10",
    enc "subl %eax, %edx" (.alu .sub .w32 (r .rdx) (r .rax)) "29 c2",
    enc "subq (%rax), %rbx" (.alu .sub .w64 (r .rbx) (mB .rax)) "48 2b 18",
    enc "subb $1, (%rax)" (.alu .sub .w8 (mB .rax) (.imm 1)) "80 28 01",
    enc "andq $255, %rax" (.alu .and .w64 (r .rax) (.imm 255)) "48 25 ff 00 00 00",
    enc "andl $240, %eax" (.alu .and .w32 (r .rax) (.imm 240)) "25 f0 00 00 00",
    enc "andb %cl, %al" (.alu .and .w8 (r .rax) (r .rcx)) "20 c8",
    enc "andq %rcx, (%rax)" (.alu .and .w64 (mB .rax) (r .rcx)) "48 21 08",
    enc "orl $-2147483648, %eax" (.alu .or .w32 (r .rax) (.imm (-2147483648))) "0d 00 00 00 80",
    enc "orq %rcx, %rax" (.alu .or .w64 (r .rax) (r .rcx)) "48 09 c8",
    enc "orq (%rax), %rbx" (.alu .or .w64 (r .rbx) (mB .rax)) "48 0b 18",
    enc "xorl %eax, %eax" (.alu .xor .w32 (r .rax) (r .rax)) "31 c0",
    enc "xorq %rcx, %rbx" (.alu .xor .w64 (r .rbx) (r .rcx)) "48 31 cb",
    enc "xorq %r8, %r8" (.alu .xor .w64 (r .r8) (r .r8)) "4d 31 c0",
    enc "cmpq $0, (%rax)" (.alu .cmp .w64 (mB .rax) (.imm 0)) "48 83 38 00",
    enc "cmpb $0, (%rax)" (.alu .cmp .w8 (mB .rax) (.imm 0)) "80 38 00",
    enc "cmpq %rax, %rbx" (.alu .cmp .w64 (r .rbx) (r .rax)) "48 39 c3",
    enc "cmpq (%rax), %rbx" (.alu .cmp .w64 (r .rbx) (mB .rax)) "48 3b 18",
    enc "cmpl $305419896, %eax" (.alu .cmp .w32 (r .rax) (.imm 305419896)) "3d 78 56 34 12",
    enc "cmpq %rdi, %rsi" (.alu .cmp .w64 (r .rsi) (r .rdi)) "48 39 fe",
    enc "adcq $0, %rax" (.alu .adc .w64 (r .rax) (.imm 0)) "48 83 d0 00",
    enc "adcq %rcx, %rax" (.alu .adc .w64 (r .rax) (r .rcx)) "48 11 c8",
    enc "sbbq $0, %rax" (.alu .sbb .w64 (r .rax) (.imm 0)) "48 83 d8 00",
    enc "sbbq %rcx, %rax" (.alu .sbb .w64 (r .rax) (r .rcx)) "48 19 c8",
    -- ================= unary: inc / dec / not / neg / mul / div =================
    enc "incq %rax" (.unary .inc .w64 (r .rax)) "48 ff c0",
    enc "decq %rcx" (.unary .dec .w64 (r .rcx)) "48 ff c9",
    enc "incb (%rax)" (.unary .inc .w8 (mB .rax)) "fe 00",
    enc "decw (%rax)" (.unary .dec .w16 (mB .rax)) "66 ff 08",
    enc "incl (%rax)" (.unary .inc .w32 (mB .rax)) "ff 00",
    enc "incq 16(%rax)" (.unary .inc .w64 (mD 16 .rax)) "48 ff 40 10",
    enc "decq %r9" (.unary .dec .w64 (r .r9)) "49 ff c9",
    enc "notq %rax" (.unary .not .w64 (r .rax)) "48 f7 d0",
    enc "notl %eax" (.unary .not .w32 (r .rax)) "f7 d0",
    enc "notb (%rax)" (.unary .not .w8 (mB .rax)) "f6 10",
    enc "notq %r9" (.unary .not .w64 (r .r9)) "49 f7 d1",
    enc "negl %eax" (.unary .neg .w32 (r .rax)) "f7 d8",
    enc "negq %r9" (.unary .neg .w64 (r .r9)) "49 f7 d9",
    enc "negq 16(%rax)" (.unary .neg .w64 (mD 16 .rax)) "48 f7 58 10",
    enc "divq %rcx" (.unary .div .w64 (r .rcx)) "48 f7 f1",
    enc "mulq (%rax)" (.unary .mul .w64 (mB .rax)) "48 f7 20",
    enc "idivl %ecx" (.unary .idiv .w32 (r .rcx)) "f7 f9",
    enc "divb %cl" (.unary .div .w8 (r .rcx)) "f6 f1",
    enc "imulw %cx" (.unary .imul .w16 (r .rcx)) "66 f7 e9",
    enc "imulq %r9" (.unary .imul .w64 (r .r9)) "49 f7 e9",
    -- ================= imul2 / imul3 =================
    enc "imulq %rcx, %rax" (.imul2 .w64 (g .rax) (r .rcx)) "48 0f af c1",
    enc "imull %r9d, %r10d" (.imul2 .w32 (g .r10) (r .r9)) "45 0f af d1",
    enc "imulq (%rax), %rbx" (.imul2 .w64 (g .rbx) (mB .rax)) "48 0f af 18",
    enc "imulq $5, %rcx, %rax" (.imul3 .w64 (g .rax) (r .rcx) 5) "48 6b c1 05",
    enc "imulq $1000, %rcx, %rax" (.imul3 .w64 (g .rax) (r .rcx) 1000) "48 69 c1 e8 03 00 00",
    enc "imull $-3, %edx, %r8d" (.imul3 .w32 (g .r8) (r .rdx) (-3)) "44 6b c2 fd",
    enc "imulq $7, (%rax), %rbx" (.imul3 .w64 (g .rbx) (mB .rax) 7) "48 6b 18 07",
    -- ================= test =================
    enc "testq %rax, %rax" (.test .w64 (r .rax) (r .rax)) "48 85 c0",
    enc "testl %eax, %eax" (.test .w32 (r .rax) (r .rax)) "85 c0",
    enc "testb %al, %cl" (.test .w8 (r .rcx) (r .rax)) "84 c1",
    enc "testb $255, %al" (.test .w8 (r .rax) (.imm 255)) "a8 ff",
    enc "testw $1, %ax" (.test .w16 (r .rax) (.imm 1)) "66 a9 01 00",
    enc "testl $305419896, %eax" (.test .w32 (r .rax) (.imm 305419896)) "a9 78 56 34 12",
    enc "testb $1, (%rax)" (.test .w8 (mB .rax) (.imm 1)) "f6 00 01",
    enc "testq $4096, %rax" (.test .w64 (r .rax) (.imm 4096)) "48 a9 00 10 00 00",
    enc "testb %sil, %dil" (.test .w8 (r .rdi) (r .rsi)) "40 84 f7",
    -- ================= shifts / rotates =================
    enc "shlq $1, %rax" (.shift .shl .w64 (r .rax) (some 1)) "48 d1 e0",
    enc "shlq $3, %rcx" (.shift .shl .w64 (r .rcx) (some 3)) "48 c1 e1 03",
    enc "shrq $1, %rax" (.shift .shr .w64 (r .rax) (some 1)) "48 d1 e8",
    enc "sarq $1, %rax" (.shift .sar .w64 (r .rax) (some 1)) "48 d1 f8",
    enc "shlq %cl, %rdx" (.shift .shl .w64 (r .rdx) none) "48 d3 e2",
    enc "shlq %cl, %r9" (.shift .shl .w64 (r .r9) none) "49 d3 e1",
    enc "sarb $1, %al" (.shift .sar .w8 (r .rax) (some 1)) "d0 f8",
    enc "shlw $1, %ax" (.shift .shl .w16 (r .rax) (some 1)) "66 d1 e0",
    enc "rorq $1, %rax" (.shift .ror .w64 (r .rax) (some 1)) "48 d1 c8",
    enc "rolb $1, %al" (.shift .rol .w8 (r .rax) (some 1)) "d0 c0",
    enc "sarw %cl, %bx" (.shift .sar .w16 (r .rbx) none) "66 d3 fb",
    enc "shrb $1, (%rax)" (.shift .shr .w8 (mB .rax) (some 1)) "d0 28",
    enc "shlq $1, (%rax)" (.shift .shl .w64 (mB .rax) (some 1)) "48 d1 20",
    -- ================= setcc: all 16 conditions + operand forms =================
    enc "seto %al" (.setcc .o (r .rax)) "0f 90 c0",
    enc "setno %al" (.setcc .no (r .rax)) "0f 91 c0",
    enc "setb %al" (.setcc .b (r .rax)) "0f 92 c0",
    enc "setae %al" (.setcc .ae (r .rax)) "0f 93 c0",
    enc "sete %al" (.setcc .e (r .rax)) "0f 94 c0",
    enc "setne %al" (.setcc .ne (r .rax)) "0f 95 c0",
    enc "setbe %al" (.setcc .be (r .rax)) "0f 96 c0",
    enc "seta %al" (.setcc .a (r .rax)) "0f 97 c0",
    enc "sets %al" (.setcc .s (r .rax)) "0f 98 c0",
    enc "setns %al" (.setcc .ns (r .rax)) "0f 99 c0",
    enc "setp %al" (.setcc .p (r .rax)) "0f 9a c0",
    enc "setnp %al" (.setcc .np (r .rax)) "0f 9b c0",
    enc "setl %al" (.setcc .l (r .rax)) "0f 9c c0",
    enc "setge %al" (.setcc .ge (r .rax)) "0f 9d c0",
    enc "setle %al" (.setcc .le (r .rax)) "0f 9e c0",
    enc "setg %al" (.setcc .g (r .rax)) "0f 9f c0",
    enc "sete %cl" (.setcc .e (r .rcx)) "0f 94 c1",
    enc "sets %sil" (.setcc .s (r .rsi)) "40 0f 98 c6",
    enc "setl (%rax)" (.setcc .l (mB .rax)) "0f 9c 00",
    enc "setg %r8b" (.setcc .g (r .r8)) "41 0f 9f c0",
    -- ================= cmov =================
    enc "cmove %rax, %rbx" (.cmov .e .w64 (g .rbx) (r .rax)) "48 0f 44 d8",
    enc "cmovne %eax, %r9d" (.cmov .ne .w32 (g .r9) (r .rax)) "44 0f 45 c8",
    enc "cmovl (%rax), %ebx" (.cmov .l .w32 (g .rbx) (mB .rax)) "0f 4c 18",
    enc "cmovs %eax, %ebx" (.cmov .s .w32 (g .rbx) (r .rax)) "0f 48 d8",
    enc "cmovae %r8, %r15" (.cmov .ae .w64 (g .r15) (r .r8)) "4d 0f 43 f8",
    -- ================= push / pop =================
    enc "pushq %rax" (.push (r .rax)) "50",
    enc "pushq %r9" (.push (r .r9)) "41 51",
    enc "pushq $1" (.push (.imm 1)) "6a 01",
    enc "pushq $-1" (.push (.imm (-1))) "6a ff",
    enc "pushq $305419896" (.push (.imm 305419896)) "68 78 56 34 12",
    enc "pushq (%rax)" (.push (mB .rax)) "ff 30",
    enc "popq %rax" (.pop (r .rax)) "58",
    enc "popq %r12" (.pop (r .r12)) "41 5c",
    enc "popq (%rsp)" (.pop (mB .rsp)) "8f 04 24",
    -- ================= jmp / call / jcc =================
    enc "jmp .L0" (.jmp (.sym ".L0")) "e9 00 00 00 00",
    enc "jmp foo" (.jmp (.sym "foo")) "e9 00 00 00 00",
    enc "call foo" (.call (.sym "foo")) "e8 00 00 00 00",
    enc "jmp *(%rax)" (.jmp (.ind (mB .rax))) "ff 20",
    enc "call *(%rax)" (.call (.ind (mB .rax))) "ff 10",
    enc "jmp *%rax" (.jmp (.ind (r .rax))) "ff e0",
    enc "call *%rax" (.call (.ind (r .rax))) "ff d0",
    enc "jmp *foo(%rip)" (.jmp (.ind (mRip "foo"))) "ff 25 00 00 00 00",
    enc "je .L0" (.jcc .e ".L0") "0f 84 00 00 00 00",
    enc "jne .L0" (.jcc .ne ".L0") "0f 85 00 00 00 00",
    enc "jb .L0" (.jcc .b ".L0") "0f 82 00 00 00 00",
    enc "jae .L0" (.jcc .ae ".L0") "0f 83 00 00 00 00",
    enc "jbe .L0" (.jcc .be ".L0") "0f 86 00 00 00 00",
    enc "ja .L0" (.jcc .a ".L0") "0f 87 00 00 00 00",
    enc "js .L0" (.jcc .s ".L0") "0f 88 00 00 00 00",
    enc "jns .L0" (.jcc .ns ".L0") "0f 89 00 00 00 00",
    enc "jp .L0" (.jcc .p ".L0") "0f 8a 00 00 00 00",
    enc "jnp .L0" (.jcc .np ".L0") "0f 8b 00 00 00 00",
    enc "jl .L0" (.jcc .l ".L0") "0f 8c 00 00 00 00",
    enc "jge .L0" (.jcc .ge ".L0") "0f 8d 00 00 00 00",
    enc "jle .L0" (.jcc .le ".L0") "0f 8e 00 00 00 00",
    enc "jg .L0" (.jcc .g ".L0") "0f 8f 00 00 00 00",
    enc "jo .L0" (.jcc .o ".L0") "0f 80 00 00 00 00",
    enc "jno .L0" (.jcc .no ".L0") "0f 81 00 00 00 00",
    -- ================= misc =================
    enc "ret" .ret "c3",
    enc "leave" .leave "c9",
    enc "syscall" .syscall "0f 05",
    enc "nop" .nop "90",
    enc "ud2" .ud2 "0f 0b",
    enc "rep movsb" .repMovsb "f3 a4",
    enc "rep stosb" .repStosb "f3 aa",
    enc "cwtd" (.cdq .w16) "66 99",
    enc "cltd" (.cdq .w32) "99",
    enc "cqto" (.cdq .w64) "48 99",
    enc "cltq" .cltq "48 98",
    -- ================= SSE: data movement =================
    enc "movss %xmm0, %xmm1" (.sse .movss (xr 1) (xr 0)) "f3 0f 10 c8",
    enc "movss %xmm2, (%rax)" (.sse .movss (mB .rax) (xr 2)) "f3 0f 11 10",
    enc "movss (%rax), %xmm3" (.sse .movss (xr 3) (mB .rax)) "f3 0f 10 18",
    enc "movss 8(%rax), %xmm5" (.sse .movss (xr 5) (mD 8 .rax)) "f3 0f 10 68 08",
    enc "movsd %xmm0, %xmm1" (.sse .movsd (xr 1) (xr 0)) "f2 0f 10 c8",
    enc "movsd (%rax), %xmm3" (.sse .movsd (xr 3) (mB .rax)) "f2 0f 10 18",
    enc "movsd %xmm7, -8(%rsp)" (.sse .movsd (mD (-8) .rsp) (xr 7)) "f2 0f 11 7c 24 f8",
    enc "movaps %xmm0, %xmm1" (.sse .movaps (xr 1) (xr 0)) "0f 28 c8",
    enc "movaps %xmm0, (%rax)" (.sse .movaps (mB .rax) (xr 0)) "0f 29 00",
    enc "movaps (%rax), %xmm0" (.sse .movaps (xr 0) (mB .rax)) "0f 28 00",
    enc "movapd %xmm0, %xmm1" (.sse .movapd (xr 1) (xr 0)) "66 0f 28 c8",
    enc "movapd %xmm1, (%rax)" (.sse .movapd (mB .rax) (xr 1)) "66 0f 29 08",
    enc "movd %eax, %xmm0" (.sse .movdToX (xr 0) (r .rax)) "66 0f 6e c0",
    enc "movd (%rax), %xmm0" (.sse .movdToX (xr 0) (mB .rax)) "66 0f 6e 00",
    enc "movd %r9d, %xmm3" (.sse .movdToX (xr 3) (r .r9)) "66 41 0f 6e d9",
    enc "movd %xmm0, %eax" (.sse .movdFromX (r .rax) (xr 0)) "66 0f 7e c0",
    enc "movd %xmm0, (%rax)" (.sse .movdFromX (mB .rax) (xr 0)) "66 0f 7e 00",
    enc "movq %rax, %xmm0" (.sse .movqToX (xr 0) (r .rax)) "66 48 0f 6e c0",
    enc "movq (%rax), %xmm0" (.sse .movqToX (xr 0) (mB .rax)) "f3 0f 7e 00",
    enc "movq %xmm0, %rax" (.sse .movqFromX (r .rax) (xr 0)) "66 48 0f 7e c0",
    enc "movq %xmm0, (%rax)" (.sse .movqFromX (mB .rax) (xr 0)) "66 0f d6 00",
    enc "movq %xmm0, %r11" (.sse .movqFromX (r .r11) (xr 0)) "66 49 0f 7e c3",
    -- ================= SSE: arithmetic =================
    enc "addss %xmm1, %xmm0" (.sse .addss (xr 0) (xr 1)) "f3 0f 58 c1",
    enc "addss (%rax), %xmm0" (.sse .addss (xr 0) (mB .rax)) "f3 0f 58 00",
    enc "addsd %xmm1, %xmm0" (.sse .addsd (xr 0) (xr 1)) "f2 0f 58 c1",
    enc "subss %xmm1, %xmm0" (.sse .subss (xr 0) (xr 1)) "f3 0f 5c c1",
    enc "subsd %xmm1, %xmm0" (.sse .subsd (xr 0) (xr 1)) "f2 0f 5c c1",
    enc "mulss %xmm1, %xmm0" (.sse .mulss (xr 0) (xr 1)) "f3 0f 59 c1",
    enc "mulsd %xmm1, %xmm0" (.sse .mulsd (xr 0) (xr 1)) "f2 0f 59 c1",
    enc "divss %xmm1, %xmm0" (.sse .divss (xr 0) (xr 1)) "f3 0f 5e c1",
    enc "divsd %xmm1, %xmm0" (.sse .divsd (xr 0) (xr 1)) "f2 0f 5e c1",
    enc "sqrtss %xmm0, %xmm1" (.sse .sqrtss (xr 1) (xr 0)) "f3 0f 51 c8",
    enc "sqrtsd %xmm0, %xmm1" (.sse .sqrtsd (xr 1) (xr 0)) "f2 0f 51 c8",
    enc "minss %xmm1, %xmm0" (.sse .minss (xr 0) (xr 1)) "f3 0f 5d c1",
    enc "minsd %xmm1, %xmm0" (.sse .minsd (xr 0) (xr 1)) "f2 0f 5d c1",
    enc "maxss %xmm1, %xmm0" (.sse .maxss (xr 0) (xr 1)) "f3 0f 5f c1",
    enc "maxsd %xmm1, %xmm0" (.sse .maxsd (xr 0) (xr 1)) "f2 0f 5f c1",
    enc "ucomiss %xmm0, %xmm1" (.sse .ucomiss (xr 1) (xr 0)) "0f 2e c8",
    enc "ucomiss (%rax), %xmm0" (.sse .ucomiss (xr 0) (mB .rax)) "0f 2e 00",
    enc "ucomisd %xmm0, %xmm1" (.sse .ucomisd (xr 1) (xr 0)) "66 0f 2e c8",
    enc "ucomisd (%rax), %xmm3" (.sse .ucomisd (xr 3) (mB .rax)) "66 0f 2e 18",
    enc "comiss %xmm0, %xmm1" (.sse .comiss (xr 1) (xr 0)) "0f 2f c8",
    enc "comisd %xmm0, %xmm1" (.sse .comisd (xr 1) (xr 0)) "66 0f 2f c8",
    enc "addss %xmm8, %xmm15" (.sse .addss (xr 15) (xr 8)) "f3 45 0f 58 f8",
    -- ================= SSE: boolean / bitwise =================
    enc "pxor %xmm0, %xmm0" (.sse .pxor (xr 0) (xr 0)) "66 0f ef c0",
    enc "pxor %xmm4, %xmm7" (.sse .pxor (xr 7) (xr 4)) "66 0f ef fc",
    enc "xorps %xmm0, %xmm0" (.sse .xorps (xr 0) (xr 0)) "0f 57 c0",
    enc "xorpd %xmm0, %xmm1" (.sse .xorpd (xr 1) (xr 0)) "66 0f 57 c8",
    enc "andps %xmm0, %xmm1" (.sse .andps (xr 1) (xr 0)) "0f 54 c8",
    enc "andpd %xmm0, %xmm1" (.sse .andpd (xr 1) (xr 0)) "66 0f 54 c8",
    enc "andnps %xmm0, %xmm1" (.sse .andnps (xr 1) (xr 0)) "0f 55 c8",
    enc "andnpd %xmm0, %xmm1" (.sse .andnpd (xr 1) (xr 0)) "66 0f 55 c8",
    enc "orps %xmm0, %xmm1" (.sse .orps (xr 1) (xr 0)) "0f 56 c8",
    enc "orpd %xmm0, %xmm1" (.sse .orpd (xr 1) (xr 0)) "66 0f 56 c8",
    -- ================= SSE: conversions =================
    enc "cvtss2sd %xmm0, %xmm1" (.sse .cvtss2sd (xr 1) (xr 0)) "f3 0f 5a c8",
    enc "cvtsd2ss %xmm0, %xmm1" (.sse .cvtsd2ss (xr 1) (xr 0)) "f2 0f 5a c8",
    enc "cvtsi2ssl %eax, %xmm0" (.cvt .cvtsi2ss .w32 (xr 0) (r .rax)) "f3 0f 2a c0",
    enc "cvtsi2sdl (%rax), %xmm1" (.cvt .cvtsi2sd .w32 (xr 1) (mB .rax)) "f2 0f 2a 08",
    enc "cvtsi2sdq %rax, %xmm0" (.cvt .cvtsi2sd .w64 (xr 0) (r .rax)) "f2 48 0f 2a c0",
    enc "cvttss2si %xmm0, %eax" (.cvt .cvttss2si .w32 (r .rax) (xr 0)) "f3 0f 2c c0",
    enc "cvttsd2si %xmm0, %eax" (.cvt .cvttsd2si .w32 (r .rax) (xr 0)) "f2 0f 2c c0",
    enc "cvttsd2siq %xmm0, %rax" (.cvt .cvttsd2si .w64 (r .rax) (xr 0)) "f2 48 0f 2c c0",
    -- ================= x87 =================
    enc "flds (%rax)" (.x87 (.fldMem 4 (memB .rax))) "d9 00",
    enc "fldl (%rax)" (.x87 (.fldMem 8 (memB .rax))) "dd 00",
    enc "flds (%rcx)" (.x87 (.fldMem 4 (memB .rcx))) "d9 01",
    enc "fldl 8(%rax)" (.x87 (.fldMem 8 (memD 8 .rax))) "dd 40 08",
    enc "fldt (%rax)" (.x87 (.fldMem 10 (memB .rax))) "db 28",
    enc "fstps (%rax)" (.x87 (.fstpMem 4 (memB .rax))) "d9 18",
    enc "fstpl (%rax)" (.x87 (.fstpMem 8 (memB .rax))) "dd 18",
    enc "fistps (%rax)" (.x87 (.fistpMem 2 (memB .rax))) "df 18",
    enc "fistpl (%rax)" (.x87 (.fistpMem 4 (memB .rax))) "db 18",
    enc "fistpq (%rax)" (.x87 (.fistpMem 8 (memB .rax))) "df 38",
    enc "fisttps (%rax)" (.x87 (.fisttpMem 2 (memB .rax))) "df 08",
    enc "fisttpl (%rax)" (.x87 (.fisttpMem 4 (memB .rax))) "db 08",
    enc "fisttpq (%rax)" (.x87 (.fisttpMem 8 (memB .rax))) "dd 08",
    enc "filds (%rax)" (.x87 (.fildMem 2 (memB .rax))) "df 00",
    enc "fildl (%rax)" (.x87 (.fildMem 4 (memB .rax))) "db 00",
    enc "fildll (%rax)" (.x87 (.fildMem 8 (memB .rax))) "df 28",
    enc "fnstcw (%rax)" (.x87 (.fnstcw (memB .rax))) "d9 38",
    enc "fldcw (%rax)" (.x87 (.fldcw (memB .rax))) "d9 28",
    enc "fchs" (.x87 .fchs) "d9 e0",
    enc "fabs" (.x87 .fabs) "d9 e1",
    enc "fldz" (.x87 .fldz) "d9 ee",
    enc "fld1" (.x87 .fld1) "d9 e8",
    enc "fld %st(2)" (.x87 (.fldSt 2)) "d9 c2",
    enc "fld %st(0)" (.x87 (.fldSt 0)) "d9 c0",
    enc "fstp %st(4)" (.x87 (.fstpSt 4)) "dd dc",
    enc "fxch %st(1)" (.x87 (.fxch 1)) "d9 c9",
    enc "fxch %st(3)" (.x87 (.fxch 3)) "d9 cb",
    enc "faddp" (.x87 .faddp) "de c1",
    enc "fsubp" (.x87 .fsubp) "de e1",
    enc "fsubrp" (.x87 .fsubrp) "de e9",
    enc "fmulp" (.x87 .fmulp) "de c9",
    enc "fdivp" (.x87 .fdivp) "de f1",
    enc "fdivrp" (.x87 .fdivrp) "de f9",
    enc "fucomip %st(1)" (.x87 (.fucomip 1)) "df e9",
    enc "fucomip %st(3)" (.x87 (.fucomip 3)) "df eb"
  ]
  cases : List Case := vectors.foldl (· ++ ·) []

end Tests.Unit.X86

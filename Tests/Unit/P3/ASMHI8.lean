/-
  Tests.Unit.P3.ASMHI8 — unit tests of task PH3-L2-ASM-MOD (group "p3-asmhi8", ELEC-500 Known
  Limitations L2-G2a): x86-64 legacy high-byte registers (%ah, %ch, %dh, %bh) in assembler
  parsing, encoding, and printing.  Encoding vectors validated against GNU as.
-/
import C23
import C23.Test.Unit
import C23.Asm.Encode
import C23.Asm.Parse
import C23.Asm.Print
import C23.Core.X86

namespace Tests.Unit.P3.ASMHI8
open C23 C23.Test

def group : Group := { name := "p3-asmhi8", cases := cases }
where
  hex (bs : Array UInt8) : String :=
    " ".intercalate (bs.toList.map (fun b => let s := String.mk (Nat.toDigits 16 b.toNat); if s.length < 2 then "0" ++ s else s))
  r (x : X86.Reg) : X86.Opnd := .reg (.phys x)
  g (x : X86.Reg) : X86.GPR := .phys x
  mB (b : X86.Reg) : X86.Mem := { base := .reg (.phys b) }
  /-- Encode one instruction; render the bytes or the encoder error. -/
  encI (i : X86.Instr) : String :=
    match Asm.encode i with
    | .ok e => hex e.bytes
    | .error d => "ERROR: " ++ d.msg
  /-- Render one parsed AT&T line as its single instruction (or the error). -/
  one (att : String) : String :=
    match Asm.parseAsm "t.s" (".text\n" ++ att ++ "\n") with
    | .ok p =>
        match p.toList.filter (fun it => match it with | .instr _ => true | _ => false) with
        | [X86.AsmItem.instr i] => reprStr i
        | xs => s!"items {xs.length}"
    | .error d => "ERROR: " ++ d.msg
  /-- Parse one AT&T line and print it back through the AT&T printer. -/
  printed (att : String) : String :=
    match Asm.parseAsm "t.s" (".text\n" ++ att ++ "\n") with
    | .ok p =>
        match p.toList.filter (fun it => match it with | .instr _ => true | _ => false) with
        | [X86.AsmItem.instr i] => Asm.printInstr i
        | _ => "NOT-ONE"
    | .error d => "ERROR: " ++ d.msg
  parseCase (att : String) (i : X86.Instr) : Case :=
    eqStr s!"parse: {att}" (fun _ => let got := one att; if got == reprStr i then "ok" else got) "ok"
  encCase (att : String) (i : X86.Instr) (bytes : String) : Case :=
    eqStr s!"enc: {att}" (fun _ => encI i) bytes
  encErr (att : String) (i : X86.Instr) : Case :=
    check s!"enc-err: {att}" (fun _ => (encI i).startsWith "ERROR") s!"expected encode error, got «{encI i}»"
  prt (att : String) (expected : String) : Case :=
    eqStr s!"print: {att}" (fun _ => printed att) expected
  parseCases : List Case := [
    parseCase "movb $1, %ah" (.hi8 (.movImm .ah 1)),
    parseCase "mov $2, %ch" (.hi8 (.movImm .ch 2)),
    parseCase "movb %al, %bh" (.hi8 (.movToHi .bh (r .rax))),
    parseCase "movb %dh, %ebx" (.hi8 (.movFromHi (.reg (g .rbx)) .dh)),
    parseCase "movb %bh, %ah" (.hi8 (.movHiHi .ah .bh)),
    parseCase "movb (%rax), %dh" (.hi8 (.movToHi .dh (.mem (mB .rax)))),
    parseCase "movb %dh, 8(%rsp)" (.hi8 (.movFromHi (.mem { base := .reg (.phys .rsp), disp := 8 }) .dh)),
    parseCase "addb $1, %ah" (.hi8 (.aluImm .add .ah 1)),
    parseCase "addb %bl, %ch" (.hi8 (.aluToHi .add .ch (r .rbx))),
    parseCase "subb %dh, %al" (.hi8 (.aluFromHi .sub (r .rax) .dh)),
    parseCase "xorb %ah, %bh" (.hi8 (.aluHiHi .xor .bh .ah)),
    parseCase "testb $1, %ah" (.hi8 (.testImm .ah 1)),
    parseCase "testb %ah, %bh" (.hi8 (.testHi .ah .bh)),
    parseCase "testb %ah, (%rax)" (.hi8 (.testOp .ah (.mem (mB .rax)))),
    parseCase "notb %ah" (.hi8 (.unary .not .ah)),
    parseCase "incb %ah" (.hi8 (.unary .inc .ah)),
    parseCase "mulb %ch" (.hi8 (.unary .mul .ch)),
    parseCase "idivb %bh" (.hi8 (.unary .idiv .bh)),
    parseCase "rolb $1, %ah" (.hi8 (.shift .rol .ah (some 1))),
    parseCase "shrb $3, %bh" (.hi8 (.shift .shr .bh (some 3))),
    parseCase "sarb %cl, %bh" (.hi8 (.shift .sar .bh none)),
    parseCase "movzbl %ah, %eax" (.hi8 (.movzx .w32 (g .rax) .ah)),
        parseCase "movzbw %ch, %ax" (.hi8 (.movzx .w16 (g .rax) .ch)),
    parseCase "movsbq %bh, %rdi" (.hi8 (.movsx .w64 (g .rdi) .bh)),
    parseCase "xchgb %ah, %al" (.hi8 (.xchgHi .ah (r .rax))),
    parseCase "xchgb %ah, %bh" (.hi8 (.xchgHiHi .ah .bh))
  ]
  encCases : List Case := [
    encCase "movb $1, %ah" (.hi8 (.movImm .ah 1)) "b4 01",
    encCase "movb $-1, %bh" (.hi8 (.movImm .bh (-1))) "b7 ff",
    encCase "movb %al, %ah" (.hi8 (.movToHi .ah (r .rax))) "88 c4",
    encCase "movb %bl, %ch" (.hi8 (.movToHi .ch (r .rbx))) "88 dd",
    encCase "movb %ah, %al" (.hi8 (.movFromHi (r .rax) .ah)) "88 e0",
    encCase "movb %ch, %bl" (.hi8 (.movFromHi (r .rbx) .ch)) "88 eb",
    encCase "movb %ah, %ch" (.hi8 (.movHiHi .ch .ah)) "88 e5",
    encCase "movb %bh, %dh" (.hi8 (.movHiHi .dh .bh)) "88 fe",
    encCase "movb (%rax), %dh" (.hi8 (.movToHi .dh (.mem (mB .rax)))) "8a 30",
    encCase "movb %dh, (%rax)" (.hi8 (.movFromHi (.mem (mB .rax)) .dh)) "88 30",
    encCase "addb $1, %ah" (.hi8 (.aluImm .add .ah 1)) "80 c4 01",
    encCase "andb $15, %bh" (.hi8 (.aluImm .and .bh 15)) "80 e7 0f",
    encCase "subb $1, %dh" (.hi8 (.aluImm .sub .dh 1)) "80 ee 01",
    encCase "xorb $1, %bh" (.hi8 (.aluImm .xor .bh 1)) "80 f7 01",
    encCase "cmpb $1, %ah" (.hi8 (.aluImm .cmp .ah 1)) "80 fc 01",
    encCase "addb %al, %ah" (.hi8 (.aluToHi .add .ah (r .rax))) "00 c4",
    encCase "addb %ah, %al" (.hi8 (.aluFromHi .add (r .rax) .ah)) "00 e0",
    encCase "addb %bh, %ah" (.hi8 (.aluHiHi .add .ah .bh)) "00 fc",
    encCase "orb %bl, %ch" (.hi8 (.aluToHi .or .ch (r .rbx))) "08 dd",
    encCase "testb $1, %ah" (.hi8 (.testImm .ah 1)) "f6 c4 01",
    encCase "testb %ah, %bh" (.hi8 (.testHi .ah .bh)) "84 e7",
    encCase "testb %bh, %ah" (.hi8 (.testHi .bh .ah)) "84 fc",
    encCase "testb %ah, (%rax)" (.hi8 (.testOp .ah (.mem (mB .rax)))) "84 20",
    encCase "xchgb %ah, %al" (.hi8 (.xchgHi .ah (r .rax))) "86 e0",
    encCase "xchgb %ah, %bh" (.hi8 (.xchgHiHi .ah .bh)) "86 e7",
    encCase "xchgb %bh, %ah" (.hi8 (.xchgHiHi .bh .ah)) "86 fc",
    encCase "decb %ch" (.hi8 (.unary .dec .ch)) "fe cd",
    encCase "incb %ah" (.hi8 (.unary .inc .ah)) "fe c4",
    encCase "notb %ah" (.hi8 (.unary .not .ah)) "f6 d4",
    encCase "negb %bh" (.hi8 (.unary .neg .bh)) "f6 df",
    encCase "mulb %ch" (.hi8 (.unary .mul .ch)) "f6 e5",
    encCase "divb %ah" (.hi8 (.unary .div .ah)) "f6 f4",
    encCase "imulb %dh" (.hi8 (.unary .imul .dh)) "f6 ee",
    encCase "rolb $1, %ah" (.hi8 (.shift .rol .ah (some 1))) "d0 c4",
    encCase "rorb $3, %bh" (.hi8 (.shift .ror .bh (some 3))) "c0 cf 03",
    encCase "sarb %cl, %bh" (.hi8 (.shift .sar .bh none)) "d2 ff",
    encCase "shlb %cl, %ah" (.hi8 (.shift .shl .ah none)) "d2 e4",
    encCase "movzbl %ah, %eax" (.hi8 (.movzx .w32 (g .rax) .ah)) "0f b6 c4",
    encCase "movzbw %ch, %ax" (.hi8 (.movzx .w16 (g .rax) .ch)) "66 0f b6 c5",
    encCase "movsbl %bh, %edx" (.hi8 (.movsx .w32 (g .rdx) .bh)) "0f be d7"
  ]
  errCases : List Case := [
    encErr "movb %ah, %r8b" (.hi8 (.movToHi .ah (r .r8))),
    encErr "movb %spl, %ah" (.hi8 (.movToHi .ah (r .rsp))),
    encErr "movzbq %ah, %rax" (.hi8 (.movzx .w64 (g .rsp) .ah))
  ]
  printCases : List Case := [
    prt "movb $1, %ah" "movb $1, %ah",
    prt "movb %al, %ch" "movb %al, %ch",
    prt "movb %dh, %ebx" "movb %dh, %bl",
    prt "addb %bl, %ch" "addb %bl, %ch",
    prt "shlb $3, %bh" "shlb $3, %bh",
    prt "sarb %cl, %bh" "sarb %cl, %bh",
    prt "testb %al, %ah" "testb %al, %ah",
    prt "xchgb %ah, %bh" "xchgb %ah, %bh",
    prt "movzbl %ah, %eax" "movzbl %ah, %eax"
  ]
  cases : List Case := parseCases ++ encCases ++ errCases ++ printCases

end Tests.Unit.P3.ASMHI8

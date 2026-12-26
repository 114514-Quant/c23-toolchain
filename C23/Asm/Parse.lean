/-
  C23.Asm.Parse — parser for GNU-as AT&T syntax `.s` files (the libc startup / syscall / setjmp
  sources and `-S` output): labels, comments (`#`), directives `.text .data .rodata .bss .section
  .globl .global .weak .type .size .align .balign .p2align .byte .short .word .long .quad .zero .skip
  .ascii .asciz .string`, the DWARF record directives `.dbg_type .dbg_var .dbg_func` (L3-DBG2), and
  every instruction form of `X86.Instr` with AT&T operand syntax and size suffixes.

  OWNER: task W2-ASMTEXT. SEED STATUS: stub.
-/
import C23.Core.X86

namespace C23.Asm
open C23.X86

/-! ## Lexical helpers -/

/-- Remove a `#` comment (outside string literals) and trim whitespace. -/
def stripAsmComment (s : String) : String :=
  let rec go (q : Bool) : List Char → List Char
    | [] => []
    | '"' :: r => '"' :: go (!q) r
    | '#' :: _ => []
    | c :: r => c :: go q r
  (String.mk (go false s.toList)).trim

/-- Split an operand list on commas that are not inside parentheses. -/
def splitAsmOperands (s : String) : List String :=
  let parts := s.splitOn ","
  let rec go (depth : Nat) (acc : List String) : List String → List String
    | [] => acc.reverse
    | p :: rest =>
      let d := depth + p.toList.count '(' - p.toList.count ')'
      if depth == 0 then
        go d (p.trim :: acc) rest
      else
        match acc with
        | h :: t => go d ((h ++ "," ++ p).trim :: t) rest
        | [] => go d (p.trim :: acc) rest
  (go 0 [] parts).filter (· != "")

def regByName (s : String) : Option (Reg × Width) :=
  match s with
  | "al" => some (.rax, .w8)
  | "ax" => some (.rax, .w16)
  | "eax" => some (.rax, .w32)
  | "rax" => some (.rax, .w64)
  | "cl" => some (.rcx, .w8)
  | "cx" => some (.rcx, .w16)
  | "ecx" => some (.rcx, .w32)
  | "rcx" => some (.rcx, .w64)
  | "dl" => some (.rdx, .w8)
  | "dx" => some (.rdx, .w16)
  | "edx" => some (.rdx, .w32)
  | "rdx" => some (.rdx, .w64)
  | "bl" => some (.rbx, .w8)
  | "bx" => some (.rbx, .w16)
  | "ebx" => some (.rbx, .w32)
  | "rbx" => some (.rbx, .w64)
  | "spl" => some (.rsp, .w8)
  | "sp" => some (.rsp, .w16)
  | "esp" => some (.rsp, .w32)
  | "rsp" => some (.rsp, .w64)
  | "bpl" => some (.rbp, .w8)
  | "bp" => some (.rbp, .w16)
  | "ebp" => some (.rbp, .w32)
  | "rbp" => some (.rbp, .w64)
  | "sil" => some (.rsi, .w8)
  | "si" => some (.rsi, .w16)
  | "esi" => some (.rsi, .w32)
  | "rsi" => some (.rsi, .w64)
  | "dil" => some (.rdi, .w8)
  | "di" => some (.rdi, .w16)
  | "edi" => some (.rdi, .w32)
  | "rdi" => some (.rdi, .w64)
  | "r8b" => some (.r8, .w8)
  | "r8w" => some (.r8, .w16)
  | "r8d" => some (.r8, .w32)
  | "r8" => some (.r8, .w64)
  | "r9b" => some (.r9, .w8)
  | "r9w" => some (.r9, .w16)
  | "r9d" => some (.r9, .w32)
  | "r9" => some (.r9, .w64)
  | "r10b" => some (.r10, .w8)
  | "r10w" => some (.r10, .w16)
  | "r10d" => some (.r10, .w32)
  | "r10" => some (.r10, .w64)
  | "r11b" => some (.r11, .w8)
  | "r11w" => some (.r11, .w16)
  | "r11d" => some (.r11, .w32)
  | "r11" => some (.r11, .w64)
  | "r12b" => some (.r12, .w8)
  | "r12w" => some (.r12, .w16)
  | "r12d" => some (.r12, .w32)
  | "r12" => some (.r12, .w64)
  | "r13b" => some (.r13, .w8)
  | "r13w" => some (.r13, .w16)
  | "r13d" => some (.r13, .w32)
  | "r13" => some (.r13, .w64)
  | "r14b" => some (.r14, .w8)
  | "r14w" => some (.r14, .w16)
  | "r14d" => some (.r14, .w32)
  | "r14" => some (.r14, .w64)
  | "r15b" => some (.r15, .w8)
  | "r15w" => some (.r15, .w16)
  | "r15d" => some (.r15, .w32)
  | "r15" => some (.r15, .w64)
  | _ => none

/-- `%xmm0`..`%xmm15` (physical SSE registers). -/
def xmmByName (s : String) : Option Nat :=
  if s.startsWith "xmm" then
    let n := s.drop 3
    match n.toNat? with
    | some k => if k < 16 then some k else none
    | none => none
  else none

/- Operands -/

/-- Hex digit value. -/
def hexValAsm (c : Char) : Option Nat :=
  if c.isDigit then some (c.toNat - 48)
  else if c == 'a' || c == 'A' then some 10
  else if c == 'c' || c == 'C' then some 12
  else if c == 'd' || c == 'D' then some 13
  else if c == 'e' || c == 'E' then some 14
  else if c == 'f' || c == 'F' then some 15
  else if c == 'b' || c == 'B' then some 11
  else none

/-- Parse an integer literal: decimal, or hex `0x…` / `-0x…` (GNU as accepts hex
    immediates like `$0x10`; negative hex is plain negation). -/
def asmInt? (s : String) : Option Int :=
  let t := s.trim
  if t.startsWith "0x" || t.startsWith "0X" then hexStrVal? (t.drop 2)
  else if t.startsWith "-0x" || t.startsWith "-0X" then
    hexStrVal? (t.drop 3) |>.map (fun n => -(Int.ofNat n))
  else t.toInt?
where
  hexStrVal? (h : String) : Option Nat :=
    if h.isEmpty then none
    else h.toList.foldl (fun acc c =>
      match acc with
      | some v => (hexValAsm c).map (fun d => v * 16 + d)
      | none => none) (some 0)

def isIdentStart (c : Char) : Bool := c.isAlpha || c == '_' || c == '.' || c == '$'

def isIdentChar (c : Char) : Bool := c.isAlphanum || c == '_' || c == '.' || c == '$'

def isIdent (s : String) : Bool :=
  match s.toList with
  | [] => false
  | c :: r => isIdentStart c && r.all isIdentChar

/-- `sym`, `sym+8`, `sym-4` or a plain integer: displacement + optional symbol. -/
def parseDispSym (s : String) : Option (Int × Option String) :=
  let t := s.trim
  if t.isEmpty then some (0, none)
  else match asmInt? t with
    | some v => some (v, none)
    | none =>
      if isIdent t then some (0, some t)
      else
        let rec scan (i : Nat) (acc : List Char) : List Char → Option (Int × Option String)
          | [] => none
          | c :: r =>
            if i > 0 && (c == '+' || c == '-') then
              let sym := String.mk acc.reverse
              match asmInt? (String.mk r) with
              | some v => if isIdent sym then some (if c == '-' then -v else v, some sym) else none
              | none => none
            else scan (i + 1) (c :: acc) r
        scan 0 [] t.toList

/-- `sym`, `sym+8`, `sym-4`, `sym@tpoff`, `sym@gottpoff`, `sym@GOTPCREL`,
    `sym@PLT` (modifier case-insensitive) or a plain integer:
    displacement + optional symbol + relocation modifier. -/
def parseDispSymMod (s : String) : Option (Int × Option String × SymMod) :=
  let ati := s.toList.findIdx? (· == '@')
  match ati with
  | none =>
      match parseDispSym s with
      | some (d, sym) => some (d, sym, .none)
      | none => none
  | some i =>
      let pre := s.take i
      let md : SymMod :=
        match (s.drop (i + 1)).toLower with
        | "tpoff" => .tpoff
        | "gottpoff" => .gottpoff
        | "gotpcrel" => .gotpcrel
        | "plt" => .plt
        | _ => .none
      if md == .none then none
      else match parseDispSym pre with
        | some (d, sym) => some (d, sym, md)
        | none => none

/-- Parse a memory operand `seg:sym@mod + disp(base, index, scale)`. -/
def parseMemOperand (s : String) : Option Mem :=
  let t := s.trim
  if t.contains '(' then
    let parts := t.splitOn "("
    if parts.length != 2 then none
    else
      let pre := parts.getD 0 ""
      let inner := parts.getD 1 ""
      if !inner.endsWith ")" then none
      else
        let ps := ((inner.dropRight 1).splitOn ",").map (·.trim)
        let base : Option Base :=
          match ps.getD 0 "" with
          | "" => some .none
          | "%rip" => some .rip
          | nm =>
              let nm := if nm.startsWith "%" then nm.drop 1 else nm
              match regByName nm with | some (r, _) => some (.reg (.phys r)) | none => none
        let idx : Option (Option (GPR × Nat)) :=
          if ps.length >= 2 then
            let inm := ps.getD 1 ""
            let inm := if inm.startsWith "%" then inm.drop 1 else inm
            match regByName inm with
            | some (r, _) =>
                let sc := (ps.getD 2 "").toNat?.getD 1
                if sc == 1 || sc == 2 || sc == 4 || sc == 8 then some (some (.phys r, sc)) else none
            | none => none
          else some none
        match base, idx with
        | some b, some i =>
            match parseDispSymMod pre with
            | some (d, sym, md) => some { base := b, index := i, disp := d, sym := sym, symMod := md }
            | none => none
        | _, _ => none
  else
    match parseDispSymMod t with
    | some (d, sym, md) => some { base := .none, disp := d, sym := sym, symMod := md }
    | none => none

/-- Parse one operand: `$imm`, `%reg`, `%xmm`, `%fs:`/`%gs:`-prefixed memory, or
    a memory operand. -/
def parseOpr (s : String) : Option Opnd :=
  let t := s.trim
  if t.isEmpty then none
  else if t.startsWith "$" then
    match asmInt? (t.drop 1) with
    | some v => some (.imm v)
    | none => none
  else if t.startsWith "%fs:" then
    match parseMemOperand (t.drop 4) with
    | some m => some (.mem { m with seg := some .fs })
    | none => none
  else if t.startsWith "%gs:" then
    match parseMemOperand (t.drop 4) with
    | some m => some (.mem { m with seg := some .gs })
    | none => none
  else if t.startsWith "%" then
    let nm := (t.drop 1).trim
    match regByName nm with
    | some (r, _) => some (.reg (.phys r))
    | none =>
        match xmmByName nm with
        | some n => some (.xmm (.phys n))
        | none => none
  else
    match parseMemOperand t with
    | some m => some (.mem m)
    | none => none

/- Instructions -/

def opr1 (ops : List String) : Option Opnd :=
  match ops with
  | [a] => parseOpr a
  | _ => none

def opr2 (ops : List String) : Option (Opnd × Opnd) :=
  match ops with
  | [a, b] =>
      match parseOpr a, parseOpr b with
      | some x, some y => some (x, y)
      | _, _ => none
  | _ => none

def gprOf? : Opnd → Option GPR
  | .reg g => some g
  | _ => none

def immOf? : Opnd → Option Int
  | .imm v => some v
  | _ => none

/-- Size suffix character → width. -/
def widthOfChar (c : Char) : Option Width :=
  match c with
  | 'b' => some .w8
  | 'w' => some .w16
  | 'l' => some .w32
  | 'q' => some .w64
  | _ => none

/-- Split a mnemonic into base + size suffix (`movq` → (`"mov"`, w64)). -/
def splitSuf (m : String) : Option (String × Width) :=
  if m.length >= 2 then
    match widthOfChar (m.get! ⟨m.length - 1⟩) with
    | some w => some (m.dropRight 1, w)
    | none => none
  else none

/-- Condition code name → `Cond`. GNU as accepts the standard aliases
    (`z`/`nz`, `c`/`nc`/`nae`/`nb`, `na`/`nbe`, `pe`/`po`, `nge`/`nl`, `ng`/`nle`). -/
def condOf? (s : String) : Option Cond :=
  match s with
  | "o" => some .o | "no" => some .no
  | "b" | "c" | "nae" => some .b
  | "ae" | "nb" | "nc" => some .ae
  | "e" | "z" => some .e | "ne" | "nz" => some .ne
  | "be" | "na" => some .be | "a" | "nbe" => some .a
  | "s" => some .s | "ns" => some .ns
  | "p" | "pe" => some .p | "np" | "po" => some .np
  | "l" | "nge" => some .l | "ge" | "nl" => some .ge
  | "le" | "ng" => some .le | "g" | "nle" => some .g
  | _ => none

/-- Split a line into mnemonic and the rest (empty if no operands). -/
def splitMnem (s : String) : String × String :=
  let rec go (acc : List Char) : List Char → String × String
    | [] => (String.mk acc.reverse, "")
    | c :: r =>
      if c == ' ' || c == '\t' then
        if acc.isEmpty then go [] r else (String.mk acc.reverse, String.mk r)
      else go (c :: acc) r
  go [] s.toList

/-- A numeric local label (`1:`, `2:`): GNU as allows all-digit label names. -/
def isNumLabel (s : String) : Bool := !s.isEmpty && s.all (·.isDigit)

/-- Split a leading `label:` off a line. The colon must sit before the first
    whitespace and outside quotes, so `.section .rodata` / `.string "a:b"` are
    not mistaken for labels (the prefix would not be an identifier). -/
def splitLabel (s : String) : Option (String × String) :=
  match s.toList.findIdx? (· == ':') with
  | some i =>
      let pre := String.mk (s.toList.take i)
      if (isIdent pre && !pre.isEmpty) || isNumLabel pre then
        some (pre, String.mk (s.toList.drop (i + 1)))
      else none
  | none => none

/-- GNU as numeric local-label references: `1f` (forward) / `1b` (backward)
    refer to the numeric label `1`. -/
def normNumRef (s : String) : String :=
  if s.length >= 2 then
    let last := s.get! ⟨s.length - 1⟩
    let pre := s.dropRight 1
    if (last == 'f' || last == 'b') && isNumLabel pre then pre else s
  else s

/-- Drop a trailing `@plt` / `@PLT` relocation suffix from a direct call/jmp target. -/
def stripAtPlt (s : String) : String :=
  if (s.toLower).endsWith "@plt" then s.dropRight 4 else s

/-- Branch/call target: `sym` or `*`-indirect. -/
def parseTarget (s : String) : Option Target :=
  let t := s.trim
  if t.startsWith "*" then
    match parseOpr (t.drop 1) with
    | some o => some (.ind o)
    | none => none
  else some (.sym (normNumRef (stripAtPlt t)))

/-- No-operand instructions. -/
def parseNoOperand (m : String) : Option Instr :=
  match m with
  | "nop" => some .nop
  | "ret" => some .ret
  | "leave" => some .leave
  | "syscall" => some .syscall
  | "cqo" => some (.cdq .w64)
  | "cqto" => some (.cdq .w64)
  | "cdq" => some (.cdq .w32)
  | "cdqe" => some .cltq
  | "cltq" => some .cltq
  | "ud2" => some .ud2
  | "mfence" => some .mfence
  | "lfence" => some .lfence
  | "sfence" => some .sfence
  | "pause" => some .pause
  | "cpuid" => some .cpuid
  | "rdtsc" => some .rdtsc
  | "hlt" => some .hlt
  | "int3" => some .int3
  | _ => none

/-- x87 `%st(N)` stack operand. -/
def x87StIdx? (s : String) : Option Nat :=
  if s.startsWith "%st(" && s.endsWith ")" then
    ((s.drop 4).dropRight 1).trim.toNat?
  else none

/-- x87 instructions. -/
def parseX87 (m : String) (ops : List String) : Option Instr :=
  let mem1 : Option Mem :=
    match ops.head? with
    | some s => match parseOpr s with | some (.mem mm) => some mm | _ => none
    | none => none
  let stIdx : Option Nat :=
    match ops.head? with
    | some s => x87StIdx? s
    | none => none
  if ops.isEmpty then
    match m with
    | "fchs" => some (.x87 .fchs)
    | "fabs" => some (.x87 .fabs)
    | "fldz" => some (.x87 .fldz)
    | "fld1" => some (.x87 .fld1)
    | "faddp" => some (.x87 .faddp)
    | "fsubp" => some (.x87 .fsubp)
    | "fsubrp" => some (.x87 .fsubrp)
    | "fmulp" => some (.x87 .fmulp)
    | "fdivp" => some (.x87 .fdivp)
    | "fdivrp" => some (.x87 .fdivrp)
    | _ => none
  else
    match stIdx, mem1 with
    | some i, _ =>
        if m == "fld" then some (.x87 (.fldSt i))
        else if m == "fstp" then some (.x87 (.fstpSt i))
        else if m == "fxch" then some (.x87 (.fxch i))
        else if m == "fucomip" then some (.x87 (.fucomip i))
        else none
    | none, some mm =>
        if m == "fstps" then some (.x87 (.fstpMem 4 mm))
        else if m == "fstpl" then some (.x87 (.fstpMem 8 mm))
        else if m == "fstpt" then some (.x87 (.fstpMem 10 mm))
        else if m == "flds" then some (.x87 (.fldMem 4 mm))
        else if m == "fldl" then some (.x87 (.fldMem 8 mm))
        else if m == "fldt" then some (.x87 (.fldMem 10 mm))
        else if m == "filds" then some (.x87 (.fildMem 2 mm))
        else if m == "fildl" then some (.x87 (.fildMem 4 mm))
        else if m == "fildll" then some (.x87 (.fildMem 8 mm))
        else if m == "fistps" then some (.x87 (.fistpMem 2 mm))
        else if m == "fistpl" then some (.x87 (.fistpMem 4 mm))
        else if m == "fistpq" || m == "fistpll" then some (.x87 (.fistpMem 8 mm))
        else if m == "fisttps" then some (.x87 (.fisttpMem 2 mm))
        else if m == "fisttpl" then some (.x87 (.fisttpMem 4 mm))
        else if m == "fisttpq" || m == "fisttpll" then some (.x87 (.fisttpMem 8 mm))
        else if m == "fnstcw" then some (.x87 (.fnstcw mm))
        else if m == "fldcw" then some (.x87 (.fldcw mm))
        else none
    | _, _ => none

/-- SSE mnemonic (exact name). -/
def sseName? (s : String) : Option SseOp :=
  match s with
  | "movss" => some .movss | "movsd" => some .movsd
  | "movaps" => some .movaps | "movapd" => some .movapd
  | "addss" => some .addss | "addsd" => some .addsd
  | "subss" => some .subss | "subsd" => some .subsd
  | "mulss" => some .mulss | "mulsd" => some .mulsd
  | "divss" => some .divss | "divsd" => some .divsd
  | "sqrtss" => some .sqrtss | "sqrtsd" => some .sqrtsd
  | "minss" => some .minss | "minsd" => some .minsd
  | "maxss" => some .maxss | "maxsd" => some .maxsd
  | "ucomiss" => some .ucomiss | "ucomisd" => some .ucomisd
  | "comiss" => some .comiss | "comisd" => some .comisd
  | "cvtss2sd" => some .cvtss2sd | "cvtsd2ss" => some .cvtsd2ss
  | "andps" => some .andps | "andpd" => some .andpd
  | "andnps" => some .andnps | "andnpd" => some .andnpd
  | "orps" => some .orps | "orpd" => some .orpd
  | "xorps" => some .xorps | "xorpd" => some .xorpd
  | "pxor" => some .pxor
  | _ => none

def isXmm : Opnd → Bool
  | .xmm _ => true
  | _ => false

/-- Integer ALU mnemonic. -/
def aluOp? (s : String) : Option AluOp :=
  match s with
  | "add" => some .add | "or" => some .or | "adc" => some .adc | "sbb" => some .sbb
  | "and" => some .and | "sub" => some .sub | "xor" => some .xor | "cmp" => some .cmp
  | _ => none

/-- Unary arithmetic mnemonic. -/
def unOp? (s : String) : Option UnaryOp :=
  match s with
  | "not" => some .not | "neg" => some .neg | "mul" => some .mul | "imul" => some .imul
  | "div" => some .div | "idiv" => some .idiv | "inc" => some .inc | "dec" => some .dec
  | _ => none

/-- Shift/rotate mnemonic. -/
def shiftOp? (s : String) : Option ShiftOp :=
  match s with
  | "rol" => some .rol | "ror" => some .ror | "shl" => some .shl | "sal" => some .shl
  | "shr" => some .shr | "sar" => some .sar
  | _ => none


/-! ## High-byte 8-bit registers (`%ah`/`%ch`/`%dh`/`%bh`) -/

/-- A legacy high-byte register operand string (`%ah`/`%ch`/`%dh`/`%bh`).  The `%` is
    mandatory so a bare symbol named `ah` is never mistaken for a register. -/
def hiRegByName (s : String) : Option HiReg :=
  match s.trim with
  | "%ah" => some .ah | "%ch" => some .ch
  | "%dh" => some .dh | "%bh" => some .bh
  | _ => none

/-- 8-bit ALU mnemonic (`add`/`addb`, `orb`, ...). -/
def hi8AluOp? (m : String) : Option AluOp :=
  match aluOp? m with
  | some op => some op
  | none => if m.endsWith "b" then aluOp? (m.dropRight 1) else none

/-- 8-bit unary arithmetic mnemonic (`not`/`notb`, `negb`, `mulb`, `incb`, ...). -/
def hi8UnaryOp? (m : String) : Option UnaryOp :=
  match unOp? m with
  | some op => some op
  | none => if m.endsWith "b" then unOp? (m.dropRight 1) else none

/-- 8-bit shift/rotate mnemonic (`rol`/`rolb`, `salb`, ...). -/
def hi8ShiftOp? (m : String) : Option ShiftOp :=
  match shiftOp? m with
  | some op => some op
  | none => if m.endsWith "b" then (match m.dropRight 1 with
    | "rol" => some .rol | "ror" => some .ror | "shl" => some .shl
    | "sal" => some .shl | "shr" => some .shr | "sar" => some .sar
    | _ => none) else none

/-! ## Instruction dispatch -/

/-- Width of a register-name operand string (`%eax` -> w32). -/
def widthOfRegStr (s : String) : Width :=
  let n := s.trim
  let n := if n.startsWith "%" then n.drop 1 else n
  regByName n |>.map (fun p => p.2) |>.getD .w64

/-- Width of a size-suffixed mnemonic (default 64-bit). -/
def mnemWidth (m : String) : Width :=
  match splitSuf m with
  | some (_, w) => w
  | none => .w64

def movxWidths? (m : String) : Option (Bool × Width × Width) :=
  match m with
  | "movzbw" => some (false, .w16, .w8)
  | "movzbl" => some (false, .w32, .w8)
  | "movzbq" => some (false, .w64, .w8)
  | "movzwb" => some (false, .w8, .w16)
  | "movzwl" => some (false, .w32, .w16)
  | "movzwq" => some (false, .w64, .w16)
  | "movzlb" => some (false, .w8, .w32)
  | "movzlw" => some (false, .w16, .w32)
  | "movzlq" => some (false, .w64, .w32)
  | "movsbw" => some (true, .w16, .w8)
  | "movsbl" => some (true, .w32, .w8)
  | "movsbq" => some (true, .w64, .w8)
  | "movswb" => some (true, .w8, .w16)
  | "movswl" => some (true, .w32, .w16)
  | "movswq" => some (true, .w64, .w16)
  | "movslb" => some (true, .w8, .w32)
  | "movslw" => some (true, .w16, .w32)
  | "movslq" => some (true, .w64, .w32)
  | _ => none

/-- Parse an 8-bit instruction touching a legacy high-byte register into `Instr.hi8`.
    `none` when no operand names a high-byte register (the instruction goes through the
    generic paths) or the form is unsupported. -/
def parseHi8 (m : String) (ops : List String) : Option Instr :=
  match ops with
  | [a, b] =>
      let ha := hiRegByName a
      let hb := hiRegByName b
      if ha.isNone && hb.isNone then none
      else if m == "mov" || m == "movb" then
        -- AT&T `movb src, dst`
        match hb with
        | some d =>
            match ha with
            | some s => some (.hi8 (.movHiHi d s))
            | none =>
                match parseOpr a with
                | some (.imm v) => some (.hi8 (.movImm d v))
                | some s => some (.hi8 (.movToHi d s))
                | none => none
        | none =>
            match parseOpr b with
            | some d => some (.hi8 (.movFromHi d ha.get!))
            | none => none
      else if m == "test" || m == "testb" then
        -- TEST is commutative: the high-byte register may sit on either side
        match ha, hb with
        | some x, some y => some (.hi8 (.testHi x y))
        | some x, none =>
            match parseOpr b with
            | some (.imm v) => some (.hi8 (.testImm x v))
            | some o => some (.hi8 (.testOp x o))
            | none => none
        | none, some y =>
            match parseOpr a with
            | some (.imm v) => some (.hi8 (.testImm y v))
            | some o => some (.hi8 (.testOp y o))
            | none => none
        | none, none => none
      else if m == "xchg" || m == "xchgb" then
        -- XCHG is commutative: the high-byte register may sit on either side
        match ha, hb with
        | some x, some y => some (.hi8 (.xchgHiHi x y))
        | some x, none =>
            match parseOpr b with
            | some o => some (.hi8 (.xchgHi x o))
            | none => none
        | none, some y =>
            match parseOpr a with
            | some o => some (.hi8 (.xchgHi y o))
            | none => none
        | none, none => none
      else if let some op := hi8AluOp? m then
        match hb with
        | some d =>
            match ha with
            | some s => some (.hi8 (.aluHiHi op d s))
            | none =>
                match parseOpr a with
                | some (.imm v) => some (.hi8 (.aluImm op d v))
                | some s => some (.hi8 (.aluToHi op d s))
                | none => none
        | none =>
            match parseOpr b with
            | some d => some (.hi8 (.aluFromHi op d ha.get!))
            | none => none
      else if let some (se, dw, sw) := movxWidths? m then
        -- movzbl/movzbw/movzbq/movsbl/movsbw/movsbq with a high-byte source
        if sw ≠ .w8 then none
        else match ha with
          | some h =>
              match parseOpr b with
              | some (.reg g) => some (.hi8 (if se then .movsx dw g h else .movzx dw g h))
              | _ => none
          | none => none
      else if let some op := hi8ShiftOp? m then
        match hb with
        | some d =>
            if a == "%cl" then some (.hi8 (.shift op d none))
            else match parseOpr a with
              | some (.imm v) => if v ≥ 0 && v ≤ 255 then some (.hi8 (.shift op d (some v.toNat))) else none
              | _ => none
        | none => none
      else none
  | [a] =>
      match hiRegByName a with
      | none => none
      | some d => (hi8UnaryOp? m).map (fun op => .hi8 (.unary op d))
  | _ => none
def cvtOp? (s : String) : Option CvtOp :=
  match s with
  | "cvtsi2ss" => some .cvtsi2ss
  | "cvtsi2sd" => some .cvtsi2sd
  | "cvttss2si" => some .cvttss2si
  | "cvttsd2si" => some .cvttsd2si
  | _ => none

/-- `cvtsi2s*` AT&T mnemonics: the size suffix gives the *source* width,
    which selects the op (`l` -> cvtsi2ss, `q` -> cvtsi2sd). -/
def cvtOpOf (stem : String) (_w : Width) (_hasSuf : Bool) : Option CvtOp :=
  -- the stem names the op; a suffix only gives the integer width (phase 2: the old
  -- "suffix selects the op" rule matched a wrong locked vector, fixed in ELEC-500)
  cvtOp? stem

def shiftBase? (m : String) : Option ShiftOp :=
  match shiftOp? m with
  | some op => some op
  | none => shiftOp? (m.dropRight 1)

/-- Shift count of a shift operand: `$imm` -> `some n`, `%cl` -> `none`. -/
def shiftCntOf? : Opnd -> Option (Option Nat)
  | .imm i => if i >= 0 then some (some i.toNat) else none
  | .reg _ => some none
  | _ => none

def parseOne (m : String) (a : Opnd) : Option Instr :=
  if m == "push" || m == "pushq" || m == "pushl" || m == "pushw" then some (.push a)
  else if m == "pop" || m == "popq" || m == "popl" || m == "popw" then some (.pop a)
  else if m.startsWith "set" then
    match condOf? (m.drop 3) with
    | some c => some (.setcc c a)
    | none => none
  else match unOp? m with
    | some op => some (.unary op .w64 a)
    | none => match splitSuf m with
      | some (base, w) =>
          match unOp? base with
          | some op => some (.unary op w a)
          | none => none
      | none => none

def isMovName (m : String) : Bool :=
  m == "mov" || m == "movb" || m == "movw" || m == "movl" || m == "movq" || m == "movd"

/-- `true` iff the operand string names a 64-bit GPR (`%rax`, `%r8`, ...). -/
def isR64Str (s : String) : Bool :=
  let n := s.trim
  let n := if n.startsWith "%" then n.drop 1 else n
  regByName n |>.map (fun p => p.2 == .w64) |>.getD false

/-- Width of a cvt mnemonic's integer operand: from the size suffix; without
    one, a 64-bit GPR name on the integer operand selects the 64-bit form. -/
def cvtWidth (m : String) (intOpr : String) : Width :=
  match splitSuf m with
  | some (_, w) => w
  | none => if isR64Str intOpr then .w64 else .w32

/-- `true` iff `m` (with optional size suffix) is one of the four
    cvt-family mnemonics. -/
def isCvtMnemonic (m : String) : Bool :=
  cvtOp? (match splitSuf m with | some (b, _) => b | none => m) |>.isSome

/-- Parse a cvt-family instruction (integer <-> float conversion) from raw
    operand strings: the size suffix, when present, gives the integer width;
    without one, a 64-bit register name (`%rax`) on the integer operand
    selects the 64-bit form. -/
def parseCvt (m : String) (ops : List String) : Option Instr :=
  let stem : String := match splitSuf m with | some (b, _) => b | none => m
  let hasSuf := (splitSuf m).isSome
  match ops with
  | [srcS, dstS] =>
      match parseOpr srcS, parseOpr dstS with
      | some src, some dst =>
          -- the integer operand: source of cvtsi2s*, destination of cvtt*s2si
          -- (a memory source of cvtt*s2si must not be mistaken for the integer operand:
          -- `cvttss2si (%r14), %rax` is the 64-bit form because %rax is the destination)
          let intOpr : String := if stem.startsWith "cvtt" then dstS else srcS
          let w := cvtWidth m intOpr
          cvtOpOf stem w hasSuf |>.map (fun op => Instr.cvt op w dst src)
      | _, _ => none
  | _ => none
def parseTwoRest (m : String) (a b : Opnd) : Option Instr :=
  match movxWidths? m with
  | some (se, dx, sw) => match b with
    | .reg g => some (if se then (.movsx dx sw g a) else (.movzx dx sw g a))
    | _ => none
  | none =>
    if m == "test" then some (.test .w64 b a)
    else if m == "testb" || m == "testw" || m == "testl" || m == "testq" then
      some (.test (mnemWidth m) b a)
    else if m == "imul" || m == "imulb" || m == "imulw" || m == "imull" || m == "imulq" then
      match gprOf? b with
      | some g =>
        match a with
        -- two-operand form with an immediate: `imul $n, %r` ≡ `imul $n, %r, %r`
        | .imm i => some (.imul3 (mnemWidth m) g (Opnd.reg g) i)
        | _ => some (.imul2 (mnemWidth m) g a)
      | none => none
    else match shiftBase? m with
      | some op =>
          match shiftCntOf? a with
          | some cnt => some (.shift op (mnemWidth m) b cnt)
          | _ => none
      | none =>
          match sseName? m with
          | some op => some (.sse op b a)
          | none =>
                match aluOp? m with
                | some op => some (.alu op .w64 b a)
                | none =>
                  match aluOp? (m.dropRight 1), splitSuf m with
                  | some op, some (_, w) => some (.alu op w b a)
                  | _, _ => none
def parseTwo (m : String) (a b : Opnd) : Option Instr :=
  if isMovName m then
    if isXmm a && !isXmm b then
      if m == "movd" then some (.sse .movdFromX b a)
      else if m == "movq" then some (.sse .movqFromX b a)
      else none
    else if isXmm b && !isXmm a then
      if m == "movd" then some (.sse .movdToX b a)
      else if m == "movq" then some (.sse .movqToX b a)
      else none
    else some (.mov (mnemWidth m) b a)
  else if m == "movabs" || m == "movabsq" then
    match a, b with
    | .imm i, .reg g => some (.movabs g i)
    | _, _ => none
  else if m == "lea" || m == "leab" || m == "leaw" || m == "leal" || m == "leaq" then
    match b with
    | .reg g => match a with
      | .mem mm => some (.lea (mnemWidth m) g mm)
      | _ => none
    | _ => none
  else parseTwoRest m a b

def parseThree (m : String) (a b c : Opnd) : Option Instr :=
  if m == "imul" || m == "imulb" || m == "imulw" || m == "imull" || m == "imulq" then
    match a, gprOf? c with
    | .imm i, some g => some (.imul3 (mnemWidth m) g b i)
    | _, _ => none
  else none

def parseInstrN (m : String) (os : List Opnd) : Option Instr :=
  match os with
  | [] =>
      match parseNoOperand m with
      | some i => some i
      | none =>
          if m == "cwtd" then some (.cdq .w16)
          else if m == "cltd" || m == "cdq" then some (.cdq .w32)
          else none
  | [a] => parseOne m a
  | [a, b] => parseTwo m a b
  | [a, b, c] => parseThree m a b c
  | _ => none

/-- Phase-2 mnemonics (`xchg/xadd/cmpxchg/bsf/bsr/popcnt/bswap`): their width
    comes from the size suffix or, unsuffixed, from the register operand names. -/
def isPhase2Mnemonic (stem : String) : Bool :=
  stem == "xchg" || stem == "xadd" || stem == "cmpxchg" ||
  stem == "bsf" || stem == "bsr" || stem == "popcnt" || stem == "bswap"

def parsePhase2 (m : String) (ops : List String) : Option Instr :=
  let stem : String := match splitSuf m with | some (b, _) => b | none => m
  let wSuf : Option Width := match splitSuf m with | some (_, w) => some w | none => none
  let regW : Option Width :=
    match ops.filterMap (fun s =>
      let n := s.trim
      if n.startsWith "%" then some (widthOfRegStr n) else none) with
    | h :: _ => some h
    | [] => none
  let w : Width := wSuf.getD (regW.getD .w64)
  match ops.mapM parseOpr with
  | some os =>
    match stem, os with
    | "xchg", [a, b] =>
        match gprOf? a with
        | some g => some (.xchg w b g)
        | none => match gprOf? b with
          | some g => some (.xchg w a g)
          | none => none
    | "xchg", _ => none
    | "xadd", [a, b] =>
        match gprOf? a with
        | some g => some (.xadd w b g)
        | none => none
    | "xadd", _ => none
    | "cmpxchg", [a, b] =>
        match gprOf? a with
        | some g => some (.cmpxchg w b g)
        | none => none
    | "cmpxchg", _ => none
    | "bsf", [a, b] => match gprOf? b with | some g => some (.bsf w g a) | none => none
    | "bsf", _ => none
    | "bsr", [a, b] => match gprOf? b with | some g => some (.bsr w g a) | none => none
    | "bsr", _ => none
    | "popcnt", [a, b] => match gprOf? b with | some g => some (.popcnt w g a) | none => none
    | "popcnt", _ => none
    | "bswap", [a] => match gprOf? a with | some g => some (.bswap w g) | none => none
    | "bswap", _ => none
    | _, _ => none
  | none => none

def parseInstrCore (m : String) (ops : List String) : Option Instr :=
  if m.startsWith "cmov" then
    -- condition name, optionally followed by a width suffix (`cmovneq`); a bare
    -- suffix letter that is itself a condition (`cmovb`, `cmovl`) matches first
    let cond : Option Cond :=
      match condOf? (m.drop 4) with
      | some c => some c
      | none => (splitSuf m).bind (fun p => condOf? (p.1.drop 4))
    match cond with
    | some c =>
        match ops with
        | [srcS, dstS] =>
            match parseOpr srcS, parseOpr dstS with
            | some src, some (.reg g) => some (.cmov c (widthOfRegStr dstS) g src)
            | _, _ => none
        | _ => none
    | none => none
  else if m.startsWith "f" then
    parseX87 m ops
  else if isCvtMnemonic m then
    parseCvt m ops
  else if isPhase2Mnemonic (match splitSuf m with | some (b, _) => b | none => m) then
    parsePhase2 m ops
  else
    match ops.mapM parseOpr with
    | some os => parseInstrN m os
    | none => none

/-- Instruction dispatch: 8-bit instructions touching a legacy high-byte register
    (`%ah`/`%ch`/`%dh`/`%bh`) are recognised first (the generic paths cannot name them),
    everything else goes through the phase-1/phase-2 dispatch. -/
def parseInstr' (m : String) (ops : List String) : Option Instr :=
  match parseHi8 m ops with
  | some i => some i
  | none => parseInstrCore m ops

def parseInstr (m : String) (ops : List String) : Option Instr :=
  if m == "rep" then
    match ops with
    | ["movsb"] => some .repMovsb
    | ["stosb"] => some .repStosb
    | _ => none
  else if m == "jmp" then
    match ops with
    | [s] => parseTarget s |>.map (fun t => .jmp t)
    | _ => none
  else if m == "call" then
    match ops with
    | [s] => parseTarget s |>.map (fun t => .call t)
    | _ => none
  else if m.startsWith "j" then
    match condOf? (m.drop 1) with
    | some c =>
      match ops with
      | [t] => some (.jcc c (normNumRef t))
      | _ => none
    | none => parseInstr' m ops
  else parseInstr' m ops

/-! ## Directives and top-level parser -/

/-- Little-endian bytes of an integer value in `size` bytes. -/
def intBytesLE (v : Int) (size : Nat) : Array UInt8 :=
  let m : Int := 2 ^ (8 * size)
  let n := (if v < 0 then v + m else v).toNat
  (List.range size |>.map (fun i => UInt8.ofNat ((n / 2 ^ (8 * i)) % 256))).toArray

/-- `.byte/.word/.long/.quad` value list. -/
def parseDataVals (size : Nat) (rest : String) : Option (List AsmItem) :=
  let vals := (rest.splitOn ",").map (·.trim)
  if vals.all (fun s => (asmInt? s).isSome) then
    let bs := vals.foldl (fun acc s => acc ++ intBytesLE ((asmInt? s).getD 0) size) (#[])
    some [.data (.bytes bs)]
  else
    match vals with
    | [v] =>
        match parseDispSym v with
        | some (add, some sym) => some [.data (.addr sym add size)]
        | _ => none
    | _ => none

/-- Unescape a C string body: `\n \t \r \0 \\ \"`, octal `\ooo` (1–3 digits)
    and hex `\xHH` (1–2 digits). -/
def unescapeAsm (s : String) : List UInt8 :=
  go s.toList
where
  go : List Char → List UInt8
    | [] => []
    | '\\' :: 'n' :: r => 10 :: go r
    | '\\' :: 't' :: r => 9 :: go r
    | '\\' :: 'r' :: r => 13 :: go r
    | '\\' :: '\\' :: r => 92 :: go r
    | '\\' :: '"' :: r => 34 :: go r
    | '\\' :: 'x' :: h1 :: h2 :: r =>
        if (hexValAsm h1).isSome && (hexValAsm h2).isSome then
          UInt8.ofNat ((hexValAsm h1).get! * 16 + (hexValAsm h2).get!) :: go r
        else if (hexValAsm h1).isSome then
          UInt8.ofNat (hexValAsm h1).get! :: go (h2 :: r)
        else 120 :: go (h1 :: h2 :: r)
    | '\\' :: 'x' :: h1 :: r =>
        if (hexValAsm h1).isSome then
          UInt8.ofNat (hexValAsm h1).get! :: go r
        else 120 :: go (h1 :: r)
    | '\\' :: a :: b :: c :: r =>
        if isOct a && isOct b && isOct c then
          UInt8.ofNat ((oct a) * 64 + (oct b) * 8 + (oct c)) :: go r
        else if isOct a && isOct b then
          UInt8.ofNat ((oct a) * 8 + (oct b)) :: go (c :: r)
        else if isOct a then
          UInt8.ofNat (oct a) :: go (b :: c :: r)
        else a.toNat.toUInt8 :: go (b :: c :: r)
    | '\\' :: a :: r =>
        if isOct a then UInt8.ofNat (oct a) :: go r
        else a.toNat.toUInt8 :: go r
    | c :: r => c.toNat.toUInt8 :: go r
  isOct (c : Char) : Bool := c == '0' || c == '1' || c == '2' || c == '3' ||
    c == '4' || c == '5' || c == '6' || c == '7'
  oct (c : Char) : Nat := c.toNat - 48

/-- Section-selection parser state (`.pushsection` / `.popsection`). -/
structure ParseState where
  cur : AsmItem
  stack : List AsmItem

def initParseState : ParseState := { cur := .section .text, stack := [] }

/-- Strip one layer of quotes from a directive argument. -/
def stripQuotes (s : String) : String :=
  if s.startsWith "\"" && s.endsWith "\"" && s.length >= 2 then (s.drop 1).dropRight 1 else s

/-- `@progbits` / `%progbits` → `progbits`. -/
def stripTypeMark (s : String) : String :=
  if s.startsWith "@" || s.startsWith "%" then s.drop 1 else s

/-- Is `nm` a constructor-array section (`.init_array` / `.fini_array` / `.preinit_array`,
    with an optional numeric priority suffix, e.g. `.init_array.00101`)?  GNU as gives these
    sections the `a` and `w` flags and the matching `@init_array` / `@fini_array` type by
    default; the linker sorts the entries by that priority (task PH2-FIX-CTOR). -/
def ctorArrayType (nm : String) : Option String :=
  let stem (pfx : String) : Bool :=
    nm == pfx ||
      (nm.startsWith (pfx ++ ".") && ((nm.drop (pfx.length + 1)).toNat?).isSome)
  if stem ".init_array" || stem ".preinit_array" then some "init_array"
  else if stem ".fini_array" then some "fini_array"
  else none

/-! ## L3-DBG2 (MAN110): `.dbg_type` / `.dbg_var` / `.dbg_func` records

Textual form of the assembler-level DWARF records (the same items the compiler emits into
`-g` assembly).  Comma-separated arguments; an empty argument means `Option.none` for the
corresponding optional field.

```
.dbg_type <key>, base, <name>, <size>, <encoding>
.dbg_type <key>, pointer|const|volatile|restrict|atomic, <to-key|empty>
.dbg_type <key>, typedef, <name>, <to-key|empty>
.dbg_type <key>, struct|union, <name|empty>, <size>, <0|1 complete>[, <member>...]
                 <member> := <name>:<ty-key>@<offset>[:<bitSize>[:<bitOffset>]]
.dbg_type <key>, array, <elem-key>, <count|empty>
.dbg_type <key>, enum, <name|empty>, <size>, <underlying-key|empty>[, <Name>=<value>...]
.dbg_type <key>, func, <ret-key|empty>, <0|1 variadic>, <0|1 prototyped>[, <param-key>...]
.dbg_var  <name>, <ty-key>, breg, <dwarf-reg>, <offset>[, <key>=<val>...]
.dbg_var  <name>, <ty-key>, addr|tls, <symbol>[, <key>=<val>...]
.dbg_var  <name>, <ty-key>, none[, <key>=<val>...]
                 <key>=<val> := line=<n> | func=<sym> | param=<0|1> | external=<0|1>
.dbg_func <sym>, <ty-key>          (the `DType.func` record of function symbol `<sym>`)
```
-/

/-- An optional type-key argument: empty means `none`. -/
def dbgKeyOf (a : String) : Option Debug.TypeKey :=
  let a := a.trim
  if a.isEmpty then none else some (stripQuotes a)

/-- One struct/union member: `name:ty@offset[:bitSize[:bitOffset]]`. -/
def dbgMemberOf (a : String) : Option Debug.Member :=
  match a.splitOn ":" with
  | [] | [_] => none
  | nm :: rest =>
      match rest with
      | [tyoff] =>
          match tyoff.splitOn "@" with
          | [ty] => some { name := stripQuotes nm, ty := stripQuotes ty, offset := 0 }
          | [ty, off] => match off.trim.toNat? with
            | some o => some { name := stripQuotes nm, ty := stripQuotes ty, offset := o }
            | none => none
          | _ => none
      | [tyoff, bs] =>
          match tyoff.splitOn "@" with
          | [ty, off] => match off.trim.toNat?, bs.trim.toNat? with
            | some o, some b => some { name := stripQuotes nm, ty := stripQuotes ty,
                                       offset := o, bitSize := b, bitOffset := 8 * o }
            | _, _ => none
          | _ => none
      | [tyoff, bs, bo] =>
          match tyoff.splitOn "@" with
          | [ty, off] => match off.trim.toNat?, bs.trim.toNat?, bo.trim.toNat? with
            | some o, some b, some bo2 => some { name := stripQuotes nm, ty := stripQuotes ty,
                                                 offset := o, bitSize := b, bitOffset := bo2 }
            | _, _, _ => none
          | _ => none
      | _ => none

/-- One enumerator: `Name=value`. -/
def dbgEnumOf (a : String) : Option (String × Int) :=
  match a.splitOn "=" with
  | [n, v] => match v.trim.toInt? with
    | some i => some (stripQuotes n, i)
    | none => none
  | _ => none

/-- The type part of a `.dbg_type` directive: `<ctor>, <args...>`. -/
def dbgTypeOf (args : List String) : Option Debug.DType :=
  match args with
  | [] => none
  | ctor :: rest =>
    let ctor := ctor.trim
    if ctor == "base" then
      match rest with
      | [nm, sz, en] => match sz.trim.toNat?, en.trim.toNat? with
        | some s, some e => some (.base (stripQuotes nm) s e)
        | _, _ => none
      | _ => none
    else if ctor == "pointer" then
      match rest with | [to] => some (.pointer (dbgKeyOf to)) | _ => none
    else if ctor == "const" then
      match rest with | [to] => some (.qualified Debug.tagConst (dbgKeyOf to)) | _ => none
    else if ctor == "volatile" then
      match rest with | [to] => some (.qualified Debug.tagVolatile (dbgKeyOf to)) | _ => none
    else if ctor == "restrict" then
      match rest with | [to] => some (.qualified Debug.tagRestrict (dbgKeyOf to)) | _ => none
    else if ctor == "atomic" then
      match rest with | [to] => some (.qualified Debug.tagAtomic (dbgKeyOf to)) | _ => none
    else if ctor == "typedef" then
      match rest with
      | [nm, to] => some (.typedef (stripQuotes nm) (dbgKeyOf to))
      | _ => none
    else if ctor == "struct" || ctor == "union" then
      match rest with
      | nm :: sz :: comp :: mems =>
        match sz.trim.toNat?, comp.trim.toNat? with
        | some sz, some c =>
            let ms := mems.map dbgMemberOf
            -- a bit-field must fit in the record: bitOffset + bitSize ≤ 8 * size
            let fits := ms.all (fun o => match o with
              | some m => m.bitSize == 0 || m.bitOffset + m.bitSize <= 8 * sz
              | none => false)
            if fits then
              some (.struct (ctor == "union") (dbgKeyOf nm) sz (c == 1)
                      (ms.map (fun o => o.getD { name := "", ty := "", offset := 0 })))
            else none
        | _, _ => none
      | _ => none
    else if ctor == "array" then
      match rest with
      | [el, cnt] => match cnt.trim.toNat? with
        | some n => some (.array (stripQuotes el) n)
        | none => if cnt.trim.isEmpty then some (.array (stripQuotes el) none) else none
      | _ => none
    else if ctor == "enum" then
      match rest with
      | nm :: sz :: und :: vals =>
        match sz.trim.toNat? with
        | some s =>
            let vs := vals.map dbgEnumOf
            if vs.all (·.isSome) then
              some (.enum (dbgKeyOf nm) s (dbgKeyOf und)
                      (vs.map (fun o => o.getD ("", 0))))
            else none
        | none => none
      | _ => none
    else if ctor == "func" then
      match rest with
      | ret :: vari :: pro :: params =>
        match vari.trim.toNat?, pro.trim.toNat? with
        | some v, some p =>
            some (.func (dbgKeyOf ret) (params.map (stripQuotes ·)) (v == 1) (p == 1))
        | _, _ => none
      | _ => none
    else none

/-- The `<key>=<val>` options of a `.dbg_var` directive. -/
def dbgVarOpts (vs : List String) (v : Debug.Var) : Option Debug.Var :=
  match vs with
  | [] => some v
  | o :: rest =>
      match o.splitOn "=" with
      | ["line", n] => match n.trim.toNat? with
        | some ln => dbgVarOpts rest { v with line := ln }
        | none => none
      | ["func", f] => dbgVarOpts rest { v with func := some (stripQuotes f) }
      | ["param", b] => match b.trim.toNat? with
        | some 0 => dbgVarOpts rest { v with isParam := false }
        | some 1 => dbgVarOpts rest { v with isParam := true }
        | _ => none
      | ["external", b] => match b.trim.toNat? with
        | some 0 => dbgVarOpts rest { v with external := false }
        | some 1 => dbgVarOpts rest { v with external := true }
        | _ => none
      | _ => none

/-- A `.dbg_var` directive: `<name>, <ty>, <loc...>[, <key>=<val>...]`. -/
def dbgVarOf (args : List String) : Option Debug.Var :=
  match args with
  | [] => none
  | [_] => none
  | nm :: ty :: locArgs =>
      let loc := (locArgs.head?.getD "").trim
      if loc == "none" then
        dbgVarOpts (List.drop 1 locArgs)
          { name := stripQuotes nm, ty := stripQuotes ty, loc := .none }
      else if loc == "breg" then
        match List.drop 1 locArgs with
        | r :: o :: rest => match r.trim.toNat?, o.trim.toInt? with
          | some rr, some oo => dbgVarOpts rest
              { name := stripQuotes nm, ty := stripQuotes ty, loc := .breg rr oo }
          | _, _ => none
        | _ => none
      else if loc == "addr" || loc == "tls" then
        match List.drop 1 locArgs with
        | s :: rest => dbgVarOpts rest
            { name := stripQuotes nm, ty := stripQuotes ty,
              loc := if loc == "addr" then .addr (stripQuotes s) else .tls (stripQuotes s) }
        | _ => none
      else none

/-- One directive line (with leading `.`). Unknown directives are skipped.
    Returns the emitted items and the updated section state. -/
def parseDirective (line : String) (st : ParseState) : Option (List AsmItem × ParseState) :=
  let body := (line.drop 1).trim
  let sp := body.toList.findIdx? (fun c => c == ' ' || c == '\t')
  let name := body.take (sp.getD body.length)
  let rest := match sp with
    | some i => (body.drop (i + 1)).trim
    | none => ""
  let args := rest.splitOn "," |>.map (·.trim)
  let selOf (nm : String) : Option AsmItem :=
    if nm == ".text" then some (.section .text)
    else if nm == ".data" then some (.section .data)
    else if nm == ".rodata" then some (.section .rodata)
    else if nm == ".bss" then some (.section .bss)
    else if nm == ".tdata" then some (.section .tdata)
    else if nm == ".tbss" then some (.section .tbss)
    else if nm == ".init_array" then some (.section .initArray)
    else if nm == ".fini_array" then some (.section .finiArray)
    else none
  -- a CFI register argument: `%rbp`-style or a bare DWARF register number
  -- (rax 0, rdx 1, rcx 2, rbx 3, rsi 4, rdi 5, rbp 6, rsp 7, r8–r15 = 8–15)
  let cfiReg (a : String) : Option Reg :=
    let a := a.trim
    if a.startsWith "%" then
      match regByName (a.drop 1) with | some (r, _) => some r | none => none
    else
      match a.toNat? with
      | some 0 => some .rax | some 1 => some .rdx | some 2 => some .rcx
      | some 3 => some .rbx | some 4 => some .rsi | some 5 => some .rdi
      | some 6 => some .rbp | some 7 => some .rsp
      | some n => if n ≥ 8 && n ≤ 15 then Reg.ofNum? n else none
      | none => none
  -- a CFI integer argument (signed)
  let cfiInt (a : String) : Option Int := (a.trim).toInt?
  match name with
  | "text" => some ([.section .text], { st with cur := .section .text })
  | "data" => some ([.section .data], { st with cur := .section .data })
  | "rodata" => some ([.section .rodata], { st with cur := .section .rodata })
  | "bss" => some ([.section .bss], { st with cur := .section .bss })
  | "globl" | "global" => some ([.globl rest], st)
  | "weak" => some ([.weak rest], st)
  | "local" => some ([.localSym rest], st)
  | "set" =>
      match args with
      | [n, t] => some ([.setSym (stripQuotes n) (stripQuotes t)], st)
      | _ => some ([], st)
  | "byte" => (parseDataVals 1 rest).map (fun its => (its, st))
  | "word" | "short" | "value" => (parseDataVals 2 rest).map (fun its => (its, st))
  | "long" => (parseDataVals 4 rest).map (fun its => (its, st))
  | "quad" => (parseDataVals 8 rest).map (fun its => (its, st))
  | "ascii" | "asciz" | "string" =>
      let s := rest.trim
      if s.startsWith "\"" && s.endsWith "\"" && s.length >= 2 then
        let inner := (s.drop 1).dropRight 1
        let bs := (unescapeAsm inner).toArray
        some ([.data (.bytes (if name == "ascii" then bs else bs.push 0))], st)
      else none
  | "zero" | "skip" =>
      match rest.trim.toNat? with
      | some n => some ([.data (.zero n)], st)
      | none => none
  | "align" | "balign" | "p2align" =>
      let a := args.head?.getD rest
      match a.trim.toNat? with
      | some n => some ([.align (if name == "p2align" then 2 ^ n else n)], st)
      | none => none
  | "type" =>
      match args with
      | [s, k] =>
          let k := k.trim
          let t : SymType :=
            if k == "@function" || k == "%function" then .func
            else if k == "@object" || k == "%object" then .object
            else .notype
          some ([.symType (stripQuotes s) t], st)
      | _ => some ([], st)
  | "size" =>
      match args with
      | [s, n] =>
          match n.trim.toNat? with
          | some n => some ([.symSize (stripQuotes s) n], st)
          | none => some ([], st)  -- `.size f, .-f`: backfilled by the assembler
      | _ => some ([], st)
  | "file" =>
      -- `.file 1 "name"` (DWARF file entry)
      match (rest.splitOn " " |>.map (·.trim) |>.filter (· != "")) with
      | [n, q] =>
          match n.toNat? with
          | some k => some ([.file k (stripQuotes q)], st)
          | none => some ([], st)
      | _ => some ([], st)
  | "loc" =>
      -- `.loc file line col`
      match (rest.splitOn " " |>.map (·.trim) |>.filter (· != "")) with
      | [f, l, c] =>
          match f.toNat?, l.toNat?, c.toNat? with
          | some a, some b, some d => some ([.loc a b d], st)
          | _, _, _ => some ([], st)
      | _ => some ([], st)
  | "section" | "pushsection" =>
      -- `.section name[, "flags"[, @type[, ...]]]`: the eight known names map to
      -- `SectionKind`, any other name becomes a `sectionNamed` item.
      let args := rest.splitOn "," |>.map (·.trim)
      let nm := stripQuotes (args.head?.getD "")
      let fl := stripQuotes (args.getD 1 "")
      let ty := stripTypeMark (stripQuotes (args.getD 2 "progbits"))
      match selOf nm with
      | some item =>
          let st' := if name == "pushsection"
            then { cur := item, stack := st.cur :: st.stack }
            else { st with cur := item }
          some ([item], st')
      | none =>
          if nm.isEmpty then some ([], st)
          else
            -- the constructor-array family keeps the GNU-as defaults when the source gives
            -- no flags/type: allocatable, writable, @init_array / @fini_array
            let fl := if (ctorArrayType nm).isSome && fl.isEmpty then "aw" else fl
            let ty := match ctorArrayType nm with
              | some t => if ty == "progbits" then t else ty
              | none => ty
            let item : AsmItem := .sectionNamed nm fl ty
            let st' := if name == "pushsection"
              then { cur := item, stack := st.cur :: st.stack }
              else { st with cur := item }
            some ([item], st')
  | "popsection" | "previous" =>
      match st.stack with
      | h :: t => some ([h], { cur := h, stack := t })
      | [] => some ([], st)
  | "cfi_startproc" => some ([.instr (.cfi .startproc)], st)
  | "cfi_endproc" => some ([.instr (.cfi .endproc)], st)
  | "cfi_def_cfa" =>
      match args with
      | [r, n] => match cfiReg r, cfiInt n with
        | some rr, some nn => some ([.instr (.cfi (.defCfa rr nn))], st)
        | _, _ => some ([], st)
      | _ => some ([], st)
  | "cfi_def_cfa_offset" =>
      match args with
      | [n] => match cfiInt n with
        | some nn => some ([.instr (.cfi (.defCfaOffset nn))], st)
        | none => some ([], st)
      | _ => some ([], st)
  | "cfi_def_cfa_register" =>
      match args with
      | [r] => match cfiReg r with
        | some rr => some ([.instr (.cfi (.defCfaRegister rr))], st)
        | none => some ([], st)
      | _ => some ([], st)
  | "cfi_offset" =>
      match args with
      | [r, n] => match cfiReg r, cfiInt n with
        | some rr, some nn => some ([.instr (.cfi (.offset rr nn))], st)
        | _, _ => some ([], st)
      | _ => some ([], st)
  | "cfi_restore" =>
      match args with
      | [r] => match cfiReg r with
        | some rr => some ([.instr (.cfi (.restore rr))], st)
        | none => some ([], st)
      | _ => some ([], st)
  | "cfi_remember_state" => some ([.instr (.cfi .rememberState)], st)
  | "cfi_restore_state" => some ([.instr (.cfi (.restoreState))], st)
  -- L3-DBG2 (MAN110): DWARF type/variable/function records; malformed records are a
  -- parse error (the diagnostic names the file and line)
  | "dbg_type" => match args with
    | key :: targs => match dbgTypeOf targs with
      | some t => some ([.dbgType (stripQuotes key) t], st)
      | none => none
    | [] => none
  | "dbg_var" => match dbgVarOf args with
    | some v => some ([.dbgVar v], st)
    | none => none
  | "dbg_func" => match args with
    | [s, t] => some ([.dbgFunc (stripQuotes s) (stripQuotes t)], st)
    | _ => none
  | _ => some ([], st)

/-- Split a line on `;` statement separators (outside string literals). -/
def splitAsmStmts (s : String) : List String :=
  let rec go (q : Bool) (cur : List Char) (acc : List String) : List Char → List String
    | [] => ((String.mk cur.reverse).trim :: acc).reverse
    | ';' :: r =>
        if q then go q (';' :: cur) acc r
        else go q [] ((String.mk cur.reverse).trim :: acc) r
    | '"' :: r => go (!q) ('"' :: cur) acc r
    | c :: r => go q (c :: cur) acc r
  go false [] [] s.toList

/-- Body of one line (no label): directive, instruction, or blank. A `lock`
    mnemonic prefixes the rest of the statement. -/
def parseAsmBody (line : String) (st : ParseState) : Option (List AsmItem × ParseState) :=
  if line.isEmpty then some ([], st)
  else if line.startsWith "." then parseDirective line st
  else
    let (m, rest) := splitMnem line
    if m == "lock" then
      let (m2, rest2) := splitMnem rest
      match parseInstr m2 (splitAsmOperands rest2) with
      | some i => some ([.instr (.lock i)], st)
      | none => none
    else
      match parseInstr m (splitAsmOperands rest) with
      | some i => some ([.instr i], st)
      | none => none

/-- Parse several `;`-separated statements, concatenating their items. A bare
    `lock` / `rep` statement prefixes the next statement's instruction. -/
def parseAsmStmts (line : String) (st : ParseState) : Option (List AsmItem × ParseState) :=
  let rec go (pfx : Option String) : List String → List AsmItem → ParseState →
      Option (List AsmItem × ParseState)
    | [], acc, st' =>
        if pfx.isSome then none else some (acc, st')
    | s :: rest, acc, st' =>
        let s := s.trim
        if pfx == none && (s == "lock" || s == "rep") && rest != [] then
          go (some s) rest acc st'
        else if pfx == some "rep" && s == "movsb" then
          go none rest (AsmItem.instr .repMovsb :: acc) st'
        else if pfx == some "rep" && s == "stosb" then
          go none rest (AsmItem.instr .repStosb :: acc) st'
        else
          match parseAsmBody s st' with
          | none => none
          | some (items, st'') =>
              match pfx with
              | none => go none rest (acc ++ items) st''
              | some p =>
                  match items with
                  | [.instr i] =>
                      let i : Instr := if p == "lock" then .lock i else i
                      go none rest (acc ++ [.instr i]) st''
                  | _ => none
  go none (splitAsmStmts line) [] st

/-- One source line, possibly `label:`-prefixed. `splitLabel` is tried first so
    that dot-labels like `.Ldone:` are not silently swallowed by the directive
    branch (their labels must enter the symbol table). -/
def parseAsmLine (line : String) (st : ParseState) : Option (List AsmItem × ParseState) :=
  let line := stripAsmComment line
  match splitLabel line with
  | some (lbl, rest) =>
      match parseAsmStmts (stripAsmComment rest) st with
      | some (items, st') => some (.label lbl :: items, st')
      | none => none
  | none => parseAsmStmts line st

mutual
def stripGo (q : Bool) (acc : List Char) : List Char → List Char
  | [] => acc
  | '"' :: r => stripGo (!q) ('"' :: acc) r
  | '/' :: '*' :: r =>
      if q then stripGo q ('/' :: acc) ('*' :: r)
      else stripSkip acc r
  | c :: r => stripGo q (c :: acc) r
def stripSkip (acc : List Char) : List Char → List Char
  | [] => acc
  | '*' :: '/' :: r => stripGo false acc r
  | '\n' :: r => stripSkip ('\n' :: acc) r
  | _ :: r => stripSkip acc r
end

def stripBlockComments (src : String) : String :=
  String.mk (stripGo false [] src.toList).reverse

/-- The 64-bit register for a 32-bit one (address-register diagnostic). -/
def reg32To64 (nm : String) : Option String :=
  match nm.toLower with
  | "eax" => some "rax" | "ebx" => some "rbx" | "ecx" => some "rcx" | "edx" => some "rdx"
  | "esi" => some "rsi" | "edi" => some "rdi" | "ebp" => some "rbp" | "esp" => some "rsp"
  | "r8d" => some "r8" | "r9d" => some "r9" | "r10d" => some "r10" | "r11d" => some "r11"
  | "r12d" => some "r12" | "r13d" => some "r13" | "r14d" => some "r14" | "r15d" => some "r15"
  | _ => none

/-- A 32-bit register used as a memory address (base or index)?  The assembler encodes every
    memory operand as 64-bit — there is no 0x67 address-size prefix — so such an operand would
    be silently mis-encoded; reject it with a diagnostic (task PH2-FIX-CTOR).  Returns the
    64-bit register to use instead.  A proper fix needs a width/address-size field in the
    locked `Mem` structure of `C23/Core/X86.lean`. -/
def badAddrReg (line : String) : Option String :=
  let names : List String :=
    (((line.splitOn "(").drop 1).map (fun p =>
      ((p.splitOn ")").headD "").splitOn ",")).join
  ((names.map (fun part =>
      reg32To64 (if part.startsWith "%" then part.drop 1 else part))).find? (·.isSome)).join

/-- Diagnostic for a 32-bit register used as a memory address (task PH2-FIX-CTOR). -/
def badAddrMsg (r64 : String) : String :=
  s!"32-bit address registers are not supported; use the 64-bit register %{r64} instead"

def parseAsm (file : String) (src : String) : CResult AsmProgram :=
  go ((stripBlockComments src).splitOn "\n") 1 #[] initParseState none
where
  go (ls : List String) (ln : Nat) (acc : Array AsmItem) (st : ParseState)
      (pend : Option String) : CResult AsmProgram :=
    match ls with
    | [] =>
        if pend.isSome then
          .error { loc := { file := file, line := ln }, msg := "invalid assembly" }
        else .ok acc
    | l :: rest =>
        let t := (stripAsmComment l).trim
        let bad := if t.startsWith "." then none else badAddrReg t
        if bad.isSome then
          .error { loc := { file := file, line := ln }, msg := badAddrMsg (bad.getD "") }
        else if t == "lock" || t == "rep" then
          -- bare prefix statement: attaches to the next line's instruction
          parseAsm.go rest (ln + 1) acc st (some t)
        else
          match parseAsmLine l st with
          | some (items, st') =>
              let acc' : Array AsmItem :=
                match pend with
                | none => acc ++ items.toArray
                | some p =>
                    if p == "rep" && t == "movsb" then acc ++ #[.instr .repMovsb]
                    else if p == "rep" && t == "stosb" then acc ++ #[.instr .repStosb]
                    else match items with
                      | [.instr i] => acc ++ #[.instr (if p == "lock" then .lock i else i)]
                      | _ => acc ++ items.toArray
              parseAsm.go rest (ln + 1) acc' (if pend.isSome && items != [] then st' else st') none
          | none => .error { loc := { file := file, line := ln }, msg := "invalid assembly" }

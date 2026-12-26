/-
  Tests.Unit.P2.DWARF — unit tests of task PH2-DWARF-LINE (group "p2-dwarf", phase 2 / ELEC-500):
  the DWARF 4 encoders of `C23.Asm.Dwarf` (.debug_line, .debug_info, .debug_abbrev, .debug_str,
  .debug_aranges). Case names start with the prefix "p2-dwarf:" (verify_task selects by group).
-/
import C23
import C23.Asm.Dwarf
import C23.Test.Unit

namespace Tests.Unit.P2.DWARF
open C23 C23.Asm C23.Obj C23.Test

def rd16 (d : Array UInt8) (i : Nat) : Nat := d[i]!.toNat + 256 * d[i+1]!.toNat

def rd32 (d : Array UInt8) (i : Nat) : Nat :=
  d[i]!.toNat + 256 * (d[i+1]!.toNat + 256 * (d[i+2]!.toNat + 256 * d[i+3]!.toNat))

def rd64 (d : Array UInt8) (i : Nat) : Nat :=
  d[i]!.toNat + 256 * (d[i+1]!.toNat + 256 * (d[i+2]!.toNat + 256 * d[i+3]!.toNat +
  256 * (d[i+4]!.toNat + 256 * (d[i+5]!.toNat + 256 * (d[i+6]!.toNat + 256 * d[i+7]!.toNat)))))

/-- Decode an unsigned LEB128 at `i`: (value, index one past the value). -/
partial def ulebAt (d : Array UInt8) (i : Nat) : Nat × Nat := go d i 0 0
where
  go (d : Array UInt8) (p k acc : Nat) : Nat × Nat :=
    let b := d[p]!.toNat
    if b < 0x80 then (acc + b * 2 ^ k, p + 1) else go d (p + 1) (k + 7) (acc + (b - 0x80) * 2 ^ k)

/-- Decode a signed LEB128 at `i`: (value, index one past the value). -/
partial def slebAt (d : Array UInt8) (i : Nat) : Int × Nat := go d i 0 0
where
  go (d : Array UInt8) (p k : Nat) (acc : Int) : Int × Nat :=
    let b := d[p]!.toNat
    let v := acc + Int.ofNat ((b % 0x80) * 2 ^ k)
    if b < 0x80 then
      (if b / 0x40 == 1 then v - Int.ofNat (2 ^ (k + 7)) else v, p + 1)
    else go d (p + 1) (k + 7) v

/-- Does `hay` contain the byte sequence `needle`? -/
def seqAt (hay needle : Array UInt8) (i : Nat) : Bool :=
  (List.range needle.size).all (fun j => hay[i + j]! == needle[j]!)

def hasSeq (hay needle : Array UInt8) : Bool :=
  (List.range (hay.size - needle.size + 1)).any (seqAt hay needle)

/-- Run a line-number program: the matrix rows (address, line) it emits and the address of
    every end_sequence. -/
partial def lineRun (prog : Array UInt8) : Array (Nat × Nat) × Array Nat :=
  go prog 0 0 1 #[] #[]
where
  go (prog : Array UInt8) (p addr : Nat) (line : Int) (rows : Array (Nat × Nat))
      (ends : Array Nat) : Array (Nat × Nat) × Array Nat :=
    if p >= prog.size then (rows, ends)
    else
      let op := prog[p]!.toNat
      if op == 0x00 then
        let len := prog[p+1]!.toNat
        let sub := prog[p+2]!.toNat
        if sub == 0x02 then go prog (p + 2 + len) (rd64 prog (p+3)) line rows ends
        else if sub == 0x01 then go prog (p + 2 + len) addr line rows (ends.push addr)
        else go prog (p + 2 + len) addr line rows ends
      else if op == 0x01 then go prog (p+1) addr line (rows.push (addr, line.toNat)) ends
      else if op == 0x02 then
        let d := (ulebAt prog (p+1)).1
        let q := (ulebAt prog (p+1)).2
        go prog q (addr + d) line rows ends
      else if op == 0x03 then
        let d := (slebAt prog (p+1)).1
        let q := (slebAt prog (p+1)).2
        go prog q addr (line + d) rows ends
      else
        let q := (ulebAt prog (p+1)).2
        go prog q addr line rows ends

/-! ## Sample inputs -/

def sample : DebugInput :=
  { files := #[(1, "t.c")]
    rows := #[ { sec := 0, offset := 0, file := 1, line := 1, col := 25 },
               { sec := 0, offset := 4, file := 1, line := 2, col := 1 },
               { sec := 0, offset := 16, file := 1, line := 5, col := 9 } ]
    funcs := #[ ("f", 0, 0, 4), ("g", 0, 16, 8) ], textSize := 24 }

def dupInp : DebugInput :=
  { files := #[(1, "t.c")]
    rows := #[ { sec := 0, offset := 0, file := 1, line := 1, col := 1 },
               { sec := 0, offset := 0, file := 1, line := 1, col := 1 },
               { sec := 0, offset := 0, file := 1, line := 1, col := 1 } ] }

def twoSec : DebugInput :=
  { files := #[(1, "t.c")]
    rows := #[ { sec := 0, offset := 0, file := 1, line := 1, col := 1 },
               { sec := 2, offset := 8, file := 1, line := 2, col := 1 } ], textSize := 4 }

def secsOf (inp : DebugInput) : Array Obj.Section :=
  match buildDebugSections inp with
  | .ok s => s
  | .error _ => #[]

def secN (inp : DebugInput) (n : String) : Obj.Section :=
  ((secsOf inp).toList.find? (fun s => s.name == n)).get!

def lineProgOf (inp : DebugInput) : Array UInt8 :=
  let s := secN inp ".debug_line"
  let hdrLen := rd32 s.data 6
  s.data.extract (10 + hdrLen) s.data.size

def lineS := secN sample ".debug_line"
def infoS := secN sample ".debug_info"
def abbrevS := secN sample ".debug_abbrev"
def arangeS := secN sample ".debug_aranges"
def strS := secN sample ".debug_str"
def prog := lineProgOf sample
def twoSecLine := secN twoSec ".debug_line"

/-- Walk the .debug_info children: one (decl_line, high_pc) pair per subprogram DIE. -/
partial def infoSubprogs (inp : DebugInput) : List (Nat × Nat) :=
  let d := (secN inp ".debug_info").data
  let p0 := 33
  let p1 := (ulebAt d p0).2
  go d (p1 + 4) []
where
  go (d : Array UInt8) (p : Nat) (acc : List (Nat × Nat)) : List (Nat × Nat) :=
    if d[p]!.toNat == 0 then acc.reverse
    else
      let dl := (ulebAt d (p + 7)).1
      let p2 := (ulebAt d (p + 7)).2 + 8
      let hp := (ulebAt d p2).1
      let p3 := (ulebAt d p2).2
      go d p3 ((dl, hp) :: acc)

/-! ## Cases -/

def eqv {alpha : Type} [BEq alpha] [Repr alpha] (nm : String) (actual : alpha) (expected : alpha) : Case :=
  eq nm (fun _ => actual) expected

def cases : List Case :=
  [ check "p2-dwarf:empty-input-no-sections" (fun _ => (secsOf { rows := #[] }).isEmpty)
      "an input without .loc rows must produce no debug sections"
  , eqv "p2-dwarf:section-names" (secsOf sample |>.map (fun s => s.name) |>.toList)
      [".debug_line", ".debug_info", ".debug_abbrev", ".debug_str", ".debug_aranges"]
  , check "p2-dwarf:sections-not-allocated" (fun _ => (secsOf sample).all (fun s => !s.alloc))
      "debug sections must not be allocated"
  , check "p2-dwarf:section-size-matches-data" (fun _ => (secsOf sample).all (fun s => s.size == s.data.size))
      "section size must match its data"
  , eqv "p2-dwarf:line-version" (rd16 lineS.data 4) 4
  , eqv "p2-dwarf:line-unit-length" (rd32 lineS.data 0) (lineS.data.size - 4)
  , eqv "p2-dwarf:line-header-fields"
      (lineS.data[10]!.toNat, lineS.data[13]!.toNat, lineS.data[14]!.toNat, lineS.data[15]!.toNat)
      (1, 251, 14, 13)
  , eqv "p2-dwarf:line-std-opcode-lengths" ((lineS.data.extract 16 28).toList.map (fun x => x.toNat))
      ([1, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1] : List Nat)
  , eqv "p2-dwarf:line-file-entry" (hasSeq lineS.data (strBytes "t.c" ++ #[0])) true
  , eqv "p2-dwarf:line-rows" ((lineRun prog).1.toList) [(0, 1), (4, 2), (16, 5)]
  , eqv "p2-dwarf:line-end-sequence" ((lineRun prog).2.toList) [24]
  , eqv "p2-dwarf:line-end-sequence-bytes"
      ((lineS.data.extract (lineS.data.size - 3) lineS.data.size).toList) [0, 1, 1]
  , eqv "p2-dwarf:line-dedup" ((lineRun (lineProgOf dupInp)).1.toList) [(0, 1)]
  , eqv "p2-dwarf:line-two-sequences-syms" ((twoSecLine.relocs.map (fun r => r.sym)).toList)
      [".text", ".rodata"]
  , eqv "p2-dwarf:line-two-sequences-addends" ((twoSecLine.relocs.map (fun r => r.addend)).toList)
      [0, 8]
  , eqv "p2-dwarf:line-two-sequences-ends" ((lineRun (lineProgOf twoSec)).2.toList) [4, 8]
  , eqv "p2-dwarf:line-advance-line" (hasSeq prog #[0x03, 1] && hasSeq prog #[0x03, 3]) true
  , eqv "p2-dwarf:line-advance-pc" (hasSeq prog #[0x02, 4] && hasSeq prog #[0x02, 12]) true
  , eqv "p2-dwarf:line-set-column" (hasSeq prog #[0x05, 25] && hasSeq prog #[0x05, 1]) true
  , eqv "p2-dwarf:info-version" (rd16 infoS.data 4) 4
  , eqv "p2-dwarf:info-unit-length" (rd32 infoS.data 0) (infoS.data.size - 4)
  , eqv "p2-dwarf:info-address-size" (infoS.data[10]!.toNat) 8
  , eqv "p2-dwarf:info-cu-abbrev" (infoS.data[11]!.toNat) 1
  , eqv "p2-dwarf:info-cu-high-pc" ((ulebAt infoS.data 33).1) 24
  , eqv "p2-dwarf:info-subprogram-count" (infoSubprogs sample).length 2
  , eqv "p2-dwarf:info-subprogram-decl-lines" ((infoSubprogs sample).map (fun p => p.1)) [1, 5]
  , eqv "p2-dwarf:info-subprogram-high-pc" ((infoSubprogs sample).map (fun p => p.2)) [4, 8]
  , eqv "p2-dwarf:info-relocs" ((infoS.relocs.map (fun r => (r.sym, r.addend))).toList)
      [(".debug_str", 1), (".debug_str", 26), (".debug_str", 30), (".text", 0),
       (".debug_line", 0), (".debug_str", 32), (".text", 0), (".debug_str", 34),
       (".text", 16), (".debug_abbrev", 0)]
  , eqv "p2-dwarf:aranges-relocs" ((arangeS.relocs.map (fun r => (r.sym, r.addend))).toList)
      [(".debug_info", 0)]
  , eqv "p2-dwarf:abbrev-cu-decl"
      (abbrevS.data[0]!.toNat, abbrevS.data[1]!.toNat, abbrevS.data[2]!.toNat) (1, 0x11, 1)
  , eqv "p2-dwarf:abbrev-subprogram" (hasSeq abbrevS.data #[2, 0x2e, 0]) true
  , check "p2-dwarf:abbrev-forms"
      (fun _ => hasSeq abbrevS.data #[0x03, 0x0e] && hasSeq abbrevS.data #[0x12, 0x0f] &&
        hasSeq abbrevS.data #[0x25, 0x0e] && hasSeq abbrevS.data #[0x10, 0x17])
  , eqv "p2-dwarf:aranges-version" (rd16 arangeS.data 4) 2
  , eqv "p2-dwarf:aranges-address-size" (arangeS.data[10]!.toNat) 8
  , eqv "p2-dwarf:aranges-tuples" (rd64 arangeS.data 16, rd64 arangeS.data 24) (0, 24)
  , check "p2-dwarf:aranges-terminator"
      (fun _ => (arangeS.data.extract (arangeS.data.size - 16) arangeS.data.size).all (fun b => b == 0))
  , check "p2-dwarf:str-has-producer" (fun _ => hasSeq strS.data (strBytes dwProducer ++ #[0]))
  , check "p2-dwarf:str-has-cu-name" (fun _ => hasSeq strS.data (strBytes "t.c" ++ #[0]))
  , check "p2-dwarf:secSym-map"
      (fun _ => secSym 1 == ".data" && secSym 2 == ".rodata" && secSym 3 == ".bss" &&
        secSym 0 == ".text" && secSym 9 == ".text")
  , check "p2-dwarf:fileTable-idx"
      (fun _ =>
        let (ns, f) := fileTable #[(1, "a.c"), (2, "b.c")]
        ns.toList == ["a.c", "b.c"] && f 1 == 1 && f 2 == 2 && f 9 == 1)
  , check "p2-dwarf:fileTable-empty" (fun _ => (fileTable #[]).1.isEmpty)
  , check "p2-dwarf:uleb-roundtrip"
      (fun _ => (ulebAt (uleb 300) 0).1 == 300)
  , check "p2-dwarf:sleb-negative"
      (fun _ => (slebAt (sleb (-5)) 0).1 == -5)
  , check "p2-dwarf:line-no-redundant-set-file"
      (fun _ => !hasSeq prog #[0x04, 1])
  , check "p2-dwarf:line-is-stmt-flag" (fun _ => lineS.data[13]!.toNat == 251)
  , check "p2-dwarf:info-producer-strp"
      (fun _ => hasSeq infoS.data (uleb ((buildStrTable #[dwProducer]).2[0]!)))
  , check "p2-dwarf:info-language" (fun _ => hasSeq infoS.data (uleb dwLang))
  ]

def group : Group := { name := "p2-dwarf", cases := cases }

end Tests.Unit.P2.DWARF

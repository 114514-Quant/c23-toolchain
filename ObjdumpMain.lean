/- c23-objdump — disassembler tool. OWNER: task W2-DECODE.
   Reads an ELF64 object/executable, finds executable PROGBITS sections and
   disassembles them with `C23.Asm.decode`, printing AT&T-style debug reprs. -/
import C23.Asm.Decode

namespace Objdump

/-! ## Byte helpers -/

/-- Unsigned little-endian `n`-byte value at `off` (out-of-range reads 0). -/
def rd (bs : ByteArray) (off : Nat) (n : Nat) : Nat :=
  (List.range n).foldl (fun acc i => acc + (bs.get! (off + i)).toNat * 256 ^ i) 0

/-- Nul-terminated string at `off` (bounded, for section names). -/
def cstr (bs : ByteArray) (off : Nat) : String :=
  let max := bs.size - off
  let idxs := ((List.range (min max 256)).takeWhile (fun i => (bs.get! (off + i)).toNat != 0))
  String.mk (idxs.map (fun i => Char.ofUInt8 (bs.get! (off + i))))

def hexDigits : Array Char := "0123456789abcdef".toList.toArray

/-- Hexadecimal, no padding, no `0x` prefix. -/
def hexNat (n : Nat) : String :=
  let nibs := (List.range 16).map (fun i => hexDigits.getD ((n / 2 ^ (4 * (15 - i))) % 16) '0')
  let s := (String.mk nibs).dropWhile (fun c => c == '0')
  if s == "" then "0" else s

def hexByte (b : UInt8) : String :=
  String.mk [hexDigits.getD (b.toNat / 16) '0', hexDigits.getD (b.toNat % 16) '0']

def hexBytes (bs : ByteArray) (off : Nat) (len : Nat) : String :=
  String.intercalate " " ((List.range len).map (fun i => hexByte (bs.get! (off + i))))

/-- Strip the qualified-name noise the debug `Repr` prints. -/
def clean (s : String) : String :=
  let s1 := (s.replace "C23.X86.Instr." "").replace "C23.X86." ""
  String.intercalate " " ((s1.replace "\n" " ").splitOn " " |>.filter (fun t => t != ""))

/-! ## Disassembly of one section -/

def disasm (bs : ByteArray) (start len addr : Nat) : IO Unit := do
  let stop := start + len
  let mut off := start
  while off < stop do
    match C23.Asm.decode bs.data off with
    | some (i, n) =>
      let step := if n = 0 then 1 else min n (stop - off)
      IO.println s!"  {hexNat (addr + (off - start))}:\t{hexBytes bs off step}\t{clean (reprStr i)}"
      off := off + step
    | none => off := off + 1

/-! ## ELF64 section table walk -/

def main (args : List String) : IO UInt32 := do
  match args with
  | [] => IO.eprintln "usage: c23-objdump <file>"; return 2
  | path :: _ =>
    let bs ← IO.FS.readBinFile path
    if bs.size < 0x40 || rd bs 0 4 != 0x464C457F then
      IO.eprintln s!"c23-objdump: {path}: not an ELF file"
      return 1
    let shoff := rd bs 0x28 8
    let shent := rd bs 0x3A 2
    let shnum := rd bs 0x3C 2
    let shstr := rd bs 0x3E 2
    -- section-name string table
    let strOff := rd bs (shoff + shstr * shent + 24) 8
    for i in [0:shnum] do
      let sh := shoff + i * shent
      let ty := rd bs (sh + 4) 4
      let flags := rd bs (sh + 8) 8
      if ty == 1 && Nat.land flags 4 != 0 then
        let name := cstr bs (strOff + rd bs sh 4)
        let addr := rd bs (sh + 16) 8
        let off := rd bs (sh + 24) 8
        let size := rd bs (sh + 32) 8
        IO.println s!"Disassembly of section {name}:"
        disasm bs off size addr
    return 0

end Objdump

def main (args : List String) : IO UInt32 := Objdump.main args

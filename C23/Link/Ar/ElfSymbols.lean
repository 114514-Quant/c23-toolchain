/-
  C23.Link.Ar.ElfSymbols — minimal read-only ELF64 symbol-table scanner used by `c23ar rcs` to
  build the GNU archive symbol index: the defined global/weak symbol names of each member.
  The full relocatable-object reader is C23.Elf.Rel (task W2-ELFREL); this module deliberately
  touches only e_ident, e_shoff, the section headers, .symtab and its .strtab.

  OWNER: task W2-AR.
-/
import C23.Core.Obj

namespace C23.Link
open C23.Obj

/-- The NUL-terminated string starting at `off` (missing bytes read as 0, so a truncated
    table simply yields a shorter string). -/
def elfStrAt (d : Array UInt8) (off : Nat) : String :=
  String.mk (((d.toList.drop off).takeWhile (fun b => b != 0)).map (fun b => Char.ofNat b.toNat))

/-- Defined global/weak symbol names of an ELF64 relocatable object, in symbol-table order.
    Locals and undefined references are excluded (they never go into an archive index). -/
def elfDefinedGlobals (name : String) (b : ByteArray) : CResult (Array String) := do
  let d := b.data
  if d.size < 64 || d.extract 0 4 != #[0x7f, 0x45, 0x4c, 0x46] then
    fail s!"{name}: not an ELF object"
  if readLE d 4 1 != 2 then fail s!"{name}: not a 64-bit ELF"
  if readLE d 0x10 2 != ET_REL then fail s!"{name}: not a relocatable object"
  let shoff := readLE d 0x28 8
  let shentsize := readLE d 0x3a 2
  let shnum := readLE d 0x3c 2
  if shentsize < 64 || shoff + shentsize * shnum > d.size then
    fail s!"{name}: corrupt section headers"
  -- the SHT_SYMTAB section: (sh_offset, sh_size, sh_link = string-table section index)
  let symsec :=
    (List.range shnum).foldl (fun found i =>
      match found with
      | some _ => found
      | none =>
        let sh := shoff + i * shentsize
        if readLE d (sh + 4) 4 == SHT_SYMTAB then
          some (readLE d (sh + 0x18) 8, readLE d (sh + 0x20) 8, readLE d (sh + 0x28) 4)
        else none) none
  let some (symOff, symSize, strIdx) := symsec | fail s!"{name}: no symbol table"
  if strIdx ≥ shnum then fail s!"{name}: corrupt symbol string-table link"
  let strh := shoff + strIdx * shentsize
  let strOff := readLE d (strh + 0x18) 8
  let strSize := readLE d (strh + 0x20) 8
  if strOff + strSize > d.size || symOff + symSize > d.size then
    fail s!"{name}: corrupt symbol table"
  let mut out : Array String := #[]
  for i in [0 : symSize / 24] do
    let s := symOff + i * 24
    let stName := readLE d s 4
    let bind := readLE d (s + 4) 1 / 16
    let shndx := readLE d (s + 6) 2
    if shndx != SHN_UNDEF && (bind == STB_GLOBAL || bind == STB_WEAK) && stName < strSize then
      out := out.push (elfStrAt d (strOff + stName))
  return out

end C23.Link

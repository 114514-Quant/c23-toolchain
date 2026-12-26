/-
  C23.Core.Obj — LOCKED CORE CONTRACT.
  Relocatable object model (produced by the assembler, serialised as ELF64 ET_REL by `Elf.Rel`),
  executable image model (produced by the linker, serialised as ELF64 ET_EXEC by `Elf.Exec`),
  ELF constants, and little-endian byte helpers.
-/
import C23.Core.Basic

namespace C23.Obj

/-- x86-64 relocation types used by this toolchain. Phase 2 adds TLS (`tpoff32`, `gottpoff`, …),
    GOT/PIC (`gotpcrel`, `gotpcrelx`, `rexGotpcrelx`, `gotoff64`, `gotpc32`) and the dynamic
    relocations (`copy`, `globDat`, `jumpSlot`, `relative`) needed by P3 (shared libraries). -/
inductive RelocType where
  | abs64    -- R_X86_64_64     S + A          (8 bytes)
  | pc32     -- R_X86_64_PC32   S + A - P      (4 bytes, signed)
  | plt32    -- R_X86_64_PLT32  L + A - P      (4 bytes, signed; static link: L = S)
  | abs32    -- R_X86_64_32     S + A          (4 bytes, zero-extended must fit)
  | abs32s   -- R_X86_64_32S    S + A          (4 bytes, sign-extended must fit)
  | copy         -- R_X86_64_COPY        (5, dynamic)
  | globDat      -- R_X86_64_GLOB_DAT    (6, dynamic, 8 bytes)
  | jumpSlot     -- R_X86_64_JUMP_SLOT   (7, dynamic, 8 bytes)
  | relative     -- R_X86_64_RELATIVE    (8, dynamic, 8 bytes)
  | gotpcrel     -- R_X86_64_GOTPCREL    (9)  G + GOT + A - P
  | dtpmod64     -- R_X86_64_DTPMOD64    (16, 8 bytes)
  | dtpoff64     -- R_X86_64_DTPOFF64    (17, 8 bytes)
  | tpoff64      -- R_X86_64_TPOFF64     (18, 8 bytes)
  | tlsgd        -- R_X86_64_TLSGD       (19)
  | tlsld        -- R_X86_64_TLSLD       (20)
  | dtpoff32     -- R_X86_64_DTPOFF32    (21)
  | gottpoff     -- R_X86_64_GOTTPOFF    (22)
  | tpoff32      -- R_X86_64_TPOFF32     (23)  S + A - TP (local-exec TLS)
  | pc64         -- R_X86_64_PC64        (24, 8 bytes)
  | gotoff64     -- R_X86_64_GOTOFF64    (25, 8 bytes)
  | gotpc32      -- R_X86_64_GOTPC32     (26)
  | gotpcrelx    -- R_X86_64_GOTPCRELX   (41)
  | rexGotpcrelx -- R_X86_64_REX_GOTPCRELX (42)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def RelocType.elfNum : RelocType → Nat
  | .abs64 => 1 | .pc32 => 2 | .plt32 => 4 | .abs32 => 10 | .abs32s => 11
  | .copy => 5 | .globDat => 6 | .jumpSlot => 7 | .relative => 8 | .gotpcrel => 9
  | .dtpmod64 => 16 | .dtpoff64 => 17 | .tpoff64 => 18 | .tlsgd => 19 | .tlsld => 20
  | .dtpoff32 => 21 | .gottpoff => 22 | .tpoff32 => 23 | .pc64 => 24 | .gotoff64 => 25
  | .gotpc32 => 26 | .gotpcrelx => 41 | .rexGotpcrelx => 42

def RelocType.ofElfNum? : Nat → Option RelocType
  | 1 => some .abs64 | 2 => some .pc32 | 4 => some .plt32 | 10 => some .abs32 | 11 => some .abs32s
  | 5 => some .copy | 6 => some .globDat | 7 => some .jumpSlot | 8 => some .relative
  | 9 => some .gotpcrel | 16 => some .dtpmod64 | 17 => some .dtpoff64 | 18 => some .tpoff64
  | 19 => some .tlsgd | 20 => some .tlsld | 21 => some .dtpoff32 | 22 => some .gottpoff
  | 23 => some .tpoff32 | 24 => some .pc64 | 25 => some .gotoff64 | 26 => some .gotpc32
  | 41 => some .gotpcrelx | 42 => some .rexGotpcrelx
  | _ => none

def RelocType.size : RelocType → Nat
  | .abs64 | .globDat | .jumpSlot | .relative | .dtpmod64 | .dtpoff64 | .tpoff64 | .pc64 | .gotoff64 => 8
  | .copy => 0
  | _ => 4

structure Reloc where
  offset : Nat          -- offset within the section's data
  type : RelocType
  sym : String          -- symbol name (section symbols are named after the section, e.g. ".rodata")
  addend : Int
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive SymBind where
  | local | global | weak
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive SymKind where
  | notype | func | object | section
  /-- phase 2: STT_TLS (thread-local object; value = offset in the TLS segment image) -/
  | tls
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

structure Symbol where
  name : String
  /-- Index into `ObjFile.sections`; `none` = undefined (external reference). -/
  sec : Option Nat
  value : Nat := 0
  size : Nat := 0
  bind : SymBind := .global
  kind : SymKind := .notype
  /-- phase 2: st_other visibility (0 default, 1 internal, 2 hidden, 3 protected) -/
  visibility : Nat := 0
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

structure Section where
  name : String          -- ".text", ".data", ".rodata", ".bss", ...
  /-- `nobits` sections (.bss) have empty `data` and use `size`. -/
  nobits : Bool := false
  alloc : Bool := true
  write : Bool := false
  exec : Bool := false
  align : Nat := 1
  data : Array UInt8 := #[]
  size : Nat := 0        -- = data.size for progbits
  relocs : Array Reloc := #[]
  -- Phase 2 (all optional).
  /-- SHF_TLS (`.tdata`, `.tbss`) -/
  tls : Bool := false
  /-- SHF_MERGE / SHF_STRINGS with entry size `entSize` (string-literal merging, P3) -/
  merge : Bool := false
  strings : Bool := false
  entSize : Nat := 0
  /-- explicit `sh_type` (e.g. SHT_INIT_ARRAY = 14); 0 = PROGBITS or NOBITS from `nobits` -/
  shType : Nat := 0
  deriving Repr, BEq, Inhabited

structure ObjFile where
  name : String := ""
  sections : Array Section
  symbols : Array Symbol
  deriving Repr, BEq, Inhabited

/-- A loadable segment of the executable. -/
structure Segment where
  vaddr : Nat
  data : Array UInt8      -- file-backed bytes
  memSize : Nat           -- ≥ data.size (rest is zero-filled: .bss)
  read : Bool := true
  write : Bool := false
  exec : Bool := false
  align : Nat := 4096
  deriving Repr, BEq, Inhabited

/-- Phase 2: the PT_TLS segment (initialisation image of `.tdata` followed by `.tbss`). -/
structure TlsImage where
  vaddr : Nat
  /-- initialised part (`.tdata`) -/
  data : Array UInt8
  /-- total size including `.tbss` -/
  memSize : Nat
  align : Nat := 8
  deriving Repr, BEq, Inhabited

/-- Phase 2: a section header of the executable (debuggers need `.text`, `.debug_*`, `.symtab`).
    Non-allocated sections (`addr = 0`) carry their bytes in `data`. -/
structure ExecSection where
  name : String
  shType : Nat
  flags : Nat
  addr : Nat := 0
  data : Array UInt8 := #[]
  /-- size (for SHT_NOBITS, or allocated sections whose bytes live in a segment) -/
  size : Nat := 0
  align : Nat := 1
  link : Nat := 0
  info : Nat := 0
  entSize : Nat := 0
  deriving Repr, BEq, Inhabited

structure ExecImage where
  entry : Nat
  segments : Array Segment
  /-- Optional symbol table for debugging (name, address, size). -/
  symbols : Array (String × Nat × Nat) := #[]
  -- Phase 2 (all optional).
  /-- PT_TLS segment, if the program has thread-local objects -/
  tls : Option TlsImage := none
  /-- section header table (empty = none, the phase-1 behaviour) -/
  sections : Array ExecSection := #[]
  deriving Repr, BEq, Inhabited

/-- Default load address of the first segment (non-PIE static executable). -/
def defaultBase : Nat := 0x400000

/-! ## ELF constants -/
def EM_X86_64 : Nat := 62
def ET_REL : Nat := 1
def ET_EXEC : Nat := 2
def SHT_NULL : Nat := 0
def SHT_PROGBITS : Nat := 1
def SHT_SYMTAB : Nat := 2
def SHT_STRTAB : Nat := 3
def SHT_RELA : Nat := 4
def SHT_NOBITS : Nat := 8
def SHF_WRITE : Nat := 1
def SHF_ALLOC : Nat := 2
def SHF_EXECINSTR : Nat := 4
def SHF_INFO_LINK : Nat := 0x40
def PT_LOAD : Nat := 1
def PF_X : Nat := 1
def PF_W : Nat := 2
def PF_R : Nat := 4
def STB_LOCAL : Nat := 0
def STB_GLOBAL : Nat := 1
def STB_WEAK : Nat := 2
def STT_NOTYPE : Nat := 0
def STT_OBJECT : Nat := 1
def STT_FUNC : Nat := 2
def STT_SECTION : Nat := 3
def SHN_UNDEF : Nat := 0
-- phase 2
def ET_DYN : Nat := 3
def SHT_DYNAMIC : Nat := 6
def SHT_NOTE : Nat := 7
def SHT_DYNSYM : Nat := 11
def SHT_INIT_ARRAY : Nat := 14
def SHT_FINI_ARRAY : Nat := 15
def SHF_MERGE : Nat := 0x10
def SHF_STRINGS : Nat := 0x20
def SHF_TLS : Nat := 0x400
def PT_DYNAMIC : Nat := 2
def PT_INTERP : Nat := 3
def PT_NOTE : Nat := 4
def PT_PHDR : Nat := 6
def PT_TLS : Nat := 7
def PT_GNU_STACK : Nat := 0x6474e551
def STT_TLS : Nat := 6
def SHN_ABS : Nat := 0xfff1
def SHN_COMMON : Nat := 0xfff2

/-! ## Little-endian helpers -/

/-- Encode the low `n` bytes of `v` little-endian. -/
def leBytes (n : Nat) (v : Nat) : List UInt8 :=
  (List.range n).map (fun i => UInt8.ofNat ((v / 256 ^ i) % 256))

def u8 (v : Nat) : List UInt8 := leBytes 1 v
def u16 (v : Nat) : List UInt8 := leBytes 2 v
def u32 (v : Nat) : List UInt8 := leBytes 4 v
def u64 (v : Nat) : List UInt8 := leBytes 8 v

/-- Two's complement encoding of a signed value in `n` bytes. -/
def leBytesInt (n : Nat) (v : Int) : List UInt8 :=
  leBytes n (Int.toNat (v % ((2 : Int) ^ (8 * n))))

/-- Decode `n` little-endian bytes starting at `off` (missing bytes read as 0). -/
def readLE (bs : Array UInt8) (off n : Nat) : Nat :=
  (List.range n).foldl (fun acc i => acc + (bs.getD (off + i) 0).toNat * 256 ^ i) 0

/-- Decode a list of little-endian bytes. -/
def decodeLE : List UInt8 → Nat
  | [] => 0
  | b :: rest => b.toNat + 256 * decodeLE rest

end C23.Obj

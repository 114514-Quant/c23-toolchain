/-
  Tests.Unit.P3.SHARED — unit tests of task PH2-P3-SHARED (group "p3-shared", phase 2 P3 / ELEC-500): the ET_DYN writer (dynamic section, dynamic symbol table, hash table, dynamic relocations, PLT/GOT).
  Case names must start with the prefix "p3-shared:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.SHARED
open C23 C23.Test C23.Asm C23.Obj

/- ### helpers -/

/-- `eq` with the actual value given directly instead of as a thunk. -/
def eqv {α : Type} [BEq α] [Repr α] (name : String) (actual : α) (expected : α) : Case :=
  eq name (fun _ => actual) expected

/-- `some (f a)` when the stage succeeded, `none` on error. -/
def onOk {α β : Type} (f : α → β) (r : CResult α) : Option β :=
  match r with | .ok a => some (f a) | .error _ => none

/-- Assemble source text into a relocatable object (`none` on any failure). -/
def asmSrc (t : String) : Option Obj.ObjFile :=
  match Asm.parseAsm "t.s" t with
  | .ok items =>
    match Asm.assemble "t.o" items with
    | .ok o => some o
    | .error _ => none
  | .error _ => none

/-- Assemble source text and link it as a one-object shared object (`none` on failure). -/
def linkLib (cfg : Link.SharedConfig) (src : String) : Option Obj.ExecImage :=
  match asmSrc src with
  | some o =>
    match Link.linkShared cfg #[o] with
    | .ok img => some img
    | .error _ => none
  | none => none

/-- The byte at virtual address `addr` of the linked image (0 outside any segment). -/
def byteAt (img : Obj.ExecImage) (addr : Nat) : UInt8 :=
  match img.segments.find? (fun g => g.vaddr ≤ addr && addr < g.vaddr + g.data.size) with
  | some g => g.data.getD (addr - g.vaddr) 0
  | none => 0

/-- The bytes of section `s`, read back out of the image's loadable segments. -/
def secBytes (img : Obj.ExecImage) (s : Obj.ExecSection) : Array UInt8 :=
  ((List.range s.size).map (fun i => byteAt img (s.addr + i))).toArray

/-- The section `n` of a linked image, if present. -/
def secOf (img : Obj.ExecImage) (n : String) : Option Obj.ExecSection :=
  img.sections.find? (fun s => s.name == n)

/-- `secOf` over an optional image (the `none` of a failed link propagates). -/
def secOfIn (o : Option Obj.ExecImage) (n : String) : Option Obj.ExecSection :=
  match o with | some img => secOf img n | none => none

private instance : Repr Link.DynAction where
  reprPrec a _ :=
    match a with
    | .direct => "direct"
    | .dyn64 => "dyn64"
    | .pltJump => "pltJump"
    | .nonPic r => "nonPic " ++ r
    | .unsupported r => "unsupported " ++ r

private instance : BEq Link.DynAction where
  beq a b :=
    match a, b with
    | .direct, .direct => true
    | .dyn64, .dyn64 => true
    | .pltJump, .pltJump => true
    | .nonPic x, .nonPic y => x == y
    | .unsupported x, .unsupported y => x == y
    | _, _ => false

/-- Little-endian 32-bit value at byte `i` of `d` (0 for out of range). -/
def u32at (d : Array UInt8) (i : Nat) : Nat :=
  (List.range 4).foldl (fun acc k => acc + (d.getD (i + k) 0).toNat * 2^(8*k)) 0

/-- Little-endian 64-bit value at byte `i` of `d` (0 for out of range). -/
def u64at (d : Array UInt8) (i : Nat) : Nat :=
  (List.range 8).foldl (fun acc j => (acc + (d.getD (i + j) 0).toNat * 2^(8*j)) % 0x10000000000000000) 0

/-- The tag word of dynamic entry `k` (16-byte entries). -/
def dynTag (d : Array UInt8) (k : Nat) : Nat := u64at d (16 * k)

/-- The value word of dynamic entry `k` (16-byte entries). -/
def dynVal (d : Array UInt8) (k : Nat) : Nat := u64at d (16 * k + 8)

/-- All dynamic tags of a `.dynamic` section, in order (terminating DT_NULL included). -/
def dynTags (d : Array UInt8) : Array Nat :=
  ((List.range (d.size / 16)).map (fun k => dynTag d k)).toArray

/-- The NUL-terminated string at offset `i` of a string table (bounded to 63 chars). -/
def strAt (d : Array UInt8) (i : Nat) : String :=
  let bs := (List.range 64).map (fun j => d.getD (i + j) 0)
  let cs := (bs.takeWhile (fun b => b != 0)).map (fun b => Char.ofNat b.toNat)
  String.mk cs

/-- A minimal shared object: exported function `f`, exported data `q` holding `f`'s
    address (a dynamic R_X86_64_64) and the import `ext`. -/
def libSrc : String :=
  "\t.text\n\t.globl f\nf:\n\tret\n\t.globl q\nq:\n\t.quad f\n\t.quad ext\n"

def cases : List Case := [

  /- ### the ELF hash (DT_HASH) -/

  eqv "p3-shared: elfHash of the empty name is 0" (Link.elfHash "") 0,

  eqv "p3-shared: elfHash of \"a\" is 97" (Link.elfHash "a") 97,

  eqv "p3-shared: elfHash of \"printf\" matches the SysV value" (Link.elfHash "printf") 125371814,

  eqv "p3-shared: elfHash of \"libc.so.6\" matches the SysV value" (Link.elfHash "libc.so.6") 140899558,

  eqv "p3-shared: elfHash folds the top nibble back (hash of \"add3\")" (Link.elfHash "add3") 424563,

  /- ### the DT_HASH bucket/chain table -/

  eqv "p3-shared: elfHashTable with distinct buckets is the identity chain"
    (Link.elfHashTable ["f", "g"] 2) (2, #[1, 2], #[0, 0, 0]),

  eqv "p3-shared: elfHashTable chains colliding symbols in insertion order"
    (Link.elfHashTable ["a", "b", "c"] 2) (2, #[2, 1], #[0, 3, 0, 0]),

  check "p3-shared: elfHashTable covers every symbol index exactly once"
    (fun _ => Id.run do
      let names : List String := ["f", "g", "h", "ext", "printf"]
      let (nb, buckets, chains) := Link.elfHashTable names 3
      let n := names.length + 1
      let mut seen : Array Nat := #[]
      let mut ok := buckets.size == nb && chains.size == n
      for b in [0:nb] do
        let mut i := buckets[b]!
        let mut guard := 0
        while i != 0 && guard ≤ n do
          seen := seen.push i
          i := chains.getD i 0
          guard := guard + 1
      pure (ok && ((List.range n).all (fun i => i == 0 || (seen.filter (· == i)).size == 1)))),

  /- ### dynamic symbol / relocation entry encoding -/

  eqv "p3-shared: dynSymEntry encodes the 24-byte Elf64_Sym layout"
    ((Link.dynSymEntry 5 0x12 2 3 0x1000 7).toArray.map (·.toNat))
    #[5, 0, 0, 0, 0x12, 2, 3, 0, 0x00, 0x10, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0],

  eqv "p3-shared: relaEntry encodes the 24-byte Elf64_Rela layout"
    ((Link.relaEntry 0x100 2 1 (-4)).toArray.map (·.toNat))
    #[0x00, 0x01, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0,
      0xFC, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF],

  /- ### byte-level buffer helpers -/

  eqv "p3-shared: writeLe writes n little-endian bytes at pos"
    ((Link.writeLe (Array.mkArray 8 0) 2 4 0x0A0B0C0D).toList.map (·.toNat))
    [0, 0, 0x0D, 0x0C, 0x0B, 0x0A, 0, 0],

  eqv "p3-shared: pasteInto copies src into dst at pos"
    ((Link.pasteInto (Array.mkArray 5 0) #[9, 8] 2).toList.map (·.toNat))
    [0, 0, 9, 8, 0],

  /- ### which dynamic relocation each case generates -/

  eqv "p3-shared: abs64 against a preemptible symbol is a dynamic 8-byte relocation"
    (Link.dynAction .abs64 true) Link.DynAction.dyn64,

  eqv "p3-shared: abs64 against a local symbol is a dynamic 8-byte relocation too"
    (Link.dynAction .abs64 false) Link.DynAction.dyn64,

  eqv "p3-shared: GOTPCREL against a preemptible symbol is a GLOB_DAT slot"
    (Link.DynAction.dyn64) (Link.dynAction .rexGotpcrelx true),

  eqv "p3-shared: GOTTPOFF is an initial-exec TLS slot (TPOFF64)"
    (Link.dynAction .gottpoff true) Link.DynAction.dyn64,

  eqv "p3-shared: PLT32 against a preemptible symbol is a PLT entry with a JUMP_SLOT"
    (Link.DynAction.pltJump) (Link.dynAction .plt32 true),

  eqv "p3-shared: PLT32 against a local symbol resolves directly (no PLT)"
    (Link.DynAction.direct) (Link.dynAction .plt32 false),

  eqv "p3-shared: PC32 against a preemptible symbol is the GNU ld -fPIC error"
    (Link.DynAction.nonPic "R_X86_64_PC32") (Link.dynAction .pc32 true),

  eqv "p3-shared: PC32 against a local symbol resolves directly"
    (Link.DynAction.direct) (Link.dynAction .pc32 false),

  eqv "p3-shared: 32-bit absolute relocations are rejected in a shared object"
    (Link.DynAction.nonPic "R_X86_64_32") (Link.dynAction .abs32 false),

  eqv "p3-shared: 32S absolute relocations are rejected in a shared object"
    (Link.DynAction.nonPic "R_X86_64_32S") (Link.dynAction .abs32s true),

  /- ### the shared-object link itself -/

  eqv "p3-shared: linkShared exports a defined global through .dynsym"
    (match linkLib {} "\t.text\n\t.globl f\nf:\n\tret\n" with
     | some img =>
       (match secOf img ".dynsym" with
        | some ds =>
          let b := secBytes img ds
          (u32at b 24, b.getD 28 0, b.getD 29 0, b.getD 30 0 != 0 || b.getD 31 0 != 0)
        | none => (0, 0, 0, false))
     | none => (0, 0, 0, false))
    (1, 16, 0, true),

  eqv "p3-shared: .dynsym lists exports first, then imports"
    (match linkLib {} libSrc with
     | some img =>
       (match secOf img ".dynsym", secOf img ".dynstr" with
        | some ds, some str =>
          let b := secBytes img ds
          let s := secBytes img str
          (strAt s (u32at b 24), strAt s (u32at b 72))
        | _, _ => ("", ""))
     | none => ("", ""))
    ("f", "ext"),

  eqv "p3-shared: .dynsym sh_info is 1 (only the null local symbol)"
    (match linkLib {} libSrc with
     | some img => match secOf img ".dynsym" with | some ds => ds.info | none => 999
     | none => 999)
    1,

  eqv "p3-shared: .rela.dyn of a link with no dynamic relocations holds only .got.plt[0]"
    (match secOfIn (linkLib {} "\t.text\n\t.globl f\nf:\n\tcall g\n\tret\ng:\n\tret\n") ".rela.dyn" with
     | some s => s.size / 24
     | none => 999)
    1,

  eqv "p3-shared: abs64 against an exported symbol becomes a dynamic R_X86_64_64"
    (match linkLib {} libSrc with
     | some img =>
       (match secOf img ".rela.dyn" with
        | some s =>
          let b := secBytes img s
          (u64at b 32 / 0x100000000, u64at b 32 % 0x100000000)
        | none => (999, 999))
     | none => (999, 999))
    (3, 1),

  eqv "p3-shared: the dynamic section carries the mandatory tags"
    (match linkLib {} libSrc with
     | some img =>
       (match secOf img ".dynamic" with
        | some d =>
          let ts := dynTags (secBytes img d)
          ([4, 5, 6, 10, 11, 30, 0x6ffffffb] : List Nat).all (fun t => ts.contains t)
            && !ts.contains 22
        | none => false)
     | none => false)
    true,

  eqv "p3-shared: the dynamic section ends with DT_NULL and has no DT_TEXTREL"
    (match linkLib {} libSrc with
     | some img =>
       (match secOf img ".dynamic" with
        | some d =>
          let ts := dynTags (secBytes img d)
          ((ts.get? (ts.size - 1)).getD 999, ts.any (fun t => t == 26))
        | none => (999, true))
     | none => (999, true))
    (0, false),

  eqv "p3-shared: DT_FLAGS has DF_BIND_NOW and DT_FLAGS_1 has DF_1_NOW"
    (match linkLib {} libSrc with
     | some img =>
       (match secOf img ".dynamic" with
        | some d =>
          let b := secBytes img d
          let valOf (t : Nat) : Nat :=
            (List.range (b.size / 16)).foldl (fun acc k => if dynTag b k == t then dynVal b k else acc) 0
          ((valOf 30 &&& 8) != 0, (valOf 0x6ffffffb &&& 1) != 0)
        | none => (false, false))
     | none => (false, false))
    (true, true),

  eqv "p3-shared: -Wl,-soname records DT_SONAME pointing at the name in .dynstr"
    (match linkLib { soname := some "libfoo.so.1" } "\t.text\n\t.globl f\nf:\n\tret\n" with
     | some img =>
       (match secOf img ".dynamic", secOf img ".dynstr" with
        | some d, some str =>
          let b := secBytes img d
          let tags := dynTags b
          let valOf (t : Nat) : Nat :=
            (List.range (b.size / 16)).foldl (fun acc k => if dynTag b k == t then dynVal b k else acc) 0
          (tags.contains 14, if tags.contains 14 then strAt (secBytes img str) (valOf 14) else "")
        | _, _ => (false, ""))
     | none => (false, ""))
    (true, "libfoo.so.1"),

  eqv "p3-shared: a non-PIC PC32 against a preemptible symbol fails with the GNU ld wording"
    (match asmSrc "\t.text\n\t.globl f\nf:\n\tjmp ext\n\tret\n" with
     | some o =>
       match Link.linkShared {} #[o] with
       | .error m => m.msg.endsWith "can not be used when making a shared object; recompile with -fPIC"
       | .ok _ => false
     | none => false)
    true,

  eqv "p3-shared: a 32-bit absolute relocation fails with the GNU ld wording"
    (match asmSrc "\t.text\n\t.globl f\n\t.globl q\nq:\n\t.long ext\nf:\n\tret\n" with
     | some o =>
       match Link.linkShared {} #[o] with
       | .error m => m.msg.endsWith "relocation R_X86_64_32 against `ext' can not be used when making a shared object; recompile with -fPIC"
       | .ok _ => false
     | none => false)
    true
]

def group : Group := { name := "p3-shared", cases := cases }

end Tests.Unit.P3.SHARED

/-
  C23.Link.Ar — static archives (`ar` format: "!<arch>\n" magic, 60-byte member headers, GNU-style
  "/" symbol index and "//" long-name table, 2-byte member alignment). Reader and writer plus the
  `c23ar` tool (`c23ar rcs libx.a a.o b.o`, `c23ar t libx.a`, `c23ar x libx.a`).

  Format notes (GNU/System V):
  * member header: name[16] mtime[12] uid[6] gid[6] mode[8] size[10] fmag[2] = "`\n";
    every field is ASCII, space-padded on the right; member data is padded to an even length.
  * the "/" member is the symbol index: big-endian u32 count, then count big-endian u32 file
    offsets of member headers, then count NUL-terminated symbol names. The reader skips it.
  * the "//" member is the long-name table: entries "name/\n". A member whose name field is
    "/N" uses the name at byte offset N of that table (terminated by '/' or '\n').
  * short GNU names are stored as "name/" in the 16-byte field; long names (> 15 chars) go
    into the long-name table.

  OWNER: task W2-AR. SEED STATUS: implemented. Phase 2 (PH2-CLI-GNU): `c23ar --help` and
  `c23ar --version` follow the GNU Coding Standards (§4.8/§4.9), sharing the driver identity
  constants of `C23.Driver.Options` with `c23cc`.
-/
import C23.Core.Obj
import C23.Driver.Options
import C23.Link.Ar.ElfSymbols

namespace C23.Link

/-! ### Byte helpers -/

/-- ASCII bytes of a string. -/
def arBytes (s : String) : Array UInt8 := (s.toList.map (fun c => UInt8.ofNat c.toNat)).toArray

/-- The archive magic "!<arch>\n". -/
def arMagic : Array UInt8 := arBytes "!<arch>\n"

/-- Pad `s` with spaces to width `n` (longer strings are kept unchanged). -/
def arPad (s : String) (n : Nat) : String :=
  if s.length ≥ n then s else s ++ String.mk (List.replicate (n - s.length) ' ')

/-- ASCII bytes of `s` space-padded to width `n`. -/
def arPadBytes (s : String) (n : Nat) : Array UInt8 := arBytes (arPad s n)

/-- Big-endian 32-bit (used by the GNU symbol index). -/
def arBe32 (v : Nat) : Array UInt8 :=
  #[UInt8.ofNat (v / 0x1000000 % 0x100), UInt8.ofNat (v / 0x10000 % 0x100),
    UInt8.ofNat (v / 0x100 % 0x100), UInt8.ofNat (v % 0x100)]

/-- Decimal value of the ASCII digits of `s`; `none` if `s` is empty or has a non-digit. -/
def arParseDec (s : String) : Option Nat :=
  if s.isEmpty || s.any (fun c => !c.isDigit) then none
  else some (s.foldl (fun acc c => acc * 10 + (c.toNat - '0'.toNat)) 0)

/-- The bytes of `d` in `[i, j)` as a string, with trailing spaces trimmed (a header field). -/
def arField (d : Array UInt8) (i j : Nat) : String :=
  let s := String.mk ((d.extract i j).toList.map (fun b => Char.ofNat b.toNat))
  String.mk ((s.toList.reverse.dropWhile (· == ' ')).reverse)

/-- The long name at byte `off` of the long-name table: bytes up to the terminating '/' or '\n'. -/
def arLongName (long : Array UInt8) (off : Nat) : String :=
  let bytes := (List.range (long.size - off)).map (fun k => long.getD (off + k) 0)
  String.mk ((bytes.takeWhile (fun b => b != 0x2f && b != 0x0a)).map (fun b => Char.ofNat b.toNat))

/-- Resolve the trimmed 16-byte name field of a member header to the member's file name. -/
def arNameOf (long : Array UInt8) (nameF : String) : CResult String := do
  let rest := nameF.drop 1
  if nameF.startsWith "/" && !rest.isEmpty && rest.all Char.isDigit then
    match arParseDec rest with
    | some off =>
      if off < long.size then
        return arLongName long off
      else
        fail "archive: long-name offset out of range"
    | none => fail "archive: bad long-name offset"
  else if nameF.endsWith "/" then
    return nameF.dropRight 1
  else
    return nameF

/-- Read members from `off` on. `/` (symbol index) and `//` (long-name table) members are
    consumed but not returned; `/N` names are resolved through the long-name table. -/
partial def arReadGo (d : Array UInt8) (off : Nat) (long : Array UInt8)
    (acc : Array (String × ByteArray)) : CResult (Array (String × ByteArray)) := do
  if off ≥ d.size then return acc
  if off + 60 > d.size then fail "archive: truncated member header"
  let nameF := arField d off (off + 16)
  if d.extract (off + 58) (off + 60) != arBytes "`\n" then
    fail "archive: bad member magic"
  let some size := arParseDec (arField d (off + 48) (off + 58))
    | fail "archive: bad member size"
  if off + 60 + size > d.size then fail "archive: truncated member data"
  let data := d.extract (off + 60) (off + 60 + size)
  let next := off + 60 + size + (if size % 2 == 1 then 1 else 0)
  if nameF == "/" then
    arReadGo d next long acc
  else if nameF == "//" then
    arReadGo d next data acc
  else
    arReadGo d next long (acc.push (← arNameOf long nameF, ⟨data⟩))

/-- Members (name, contents) of an archive, in file order; the GNU symbol index and long-name
    table members are consumed but not returned. -/
def readArchive (b : ByteArray) : CResult (Array (String × ByteArray)) := do
  let d := b.data
  if d.extract 0 8 != arMagic then fail "archive: bad magic"
  arReadGo d 8 #[] #[]

/-! ### Writer -/

/-- 60-byte member header. mtime/uid/gid/mode are written as "0" (deterministic archives,
    like GNU `ar D`); `size` is the unpadded member size. -/
def writeHdr (name : String) (size : Nat) : Array UInt8 :=
  arBytes (arPad name 16 ++ arPad "0" 12 ++ arPad "0" 6 ++ arPad "0" 6 ++ arPad "0" 8
    ++ arPad (toString size) 10) ++ arBytes "`\n"

/-- One member: header + data, padded to an even length with '\n' (GNU padding byte). Short
    names are stored GNU-style as "name/"; "/"-prefixed fields (special members and "/N"
    long-name references) are kept unchanged. -/
def writeMember (name : String) (data : Array UInt8) : Array UInt8 :=
  writeHdr
    (if name.length ≤ 15 && !name.startsWith "/" then name ++ "/" else name) data.size
    ++ (if data.size % 2 == 0 then data else data.push 0x0a)

/-- The GNU "/" symbol index member contents: big-endian u32 count, then big-endian u32 file
    offsets of the member headers, then NUL-terminated names. -/
def indexBytes (syms : Array (String × Nat)) (offs : Array Nat) : Array UInt8 :=
  arBe32 syms.size
    ++ syms.foldl (fun a p => a ++ arBe32 (offs[p.2]?.getD 0)) #[]
    ++ syms.foldl (fun a p => a ++ arBytes p.1 ++ #[0]) #[]

/-- Write an archive. `symIndex` holds (symbol name, member index) pairs, emitted as a GNU "/"
    symbol index (omitted when empty); member names longer than 15 characters go into a "//"
    long-name table and are referenced as "/N". -/
def writeArchive (members : Array (String × ByteArray)) (symIndex : Array (String × Nat)) :
    ByteArray :=
  -- long-name table bytes, per-member table offset (0 = short name), per-member name field
  let longInfo : Array UInt8 × Array Nat × Array String :=
    members.foldl (fun acc m =>
      if 15 < m.1.length then
        (acc.1 ++ arBytes m.1 ++ arBytes "/\n", acc.2.1.push acc.1.size,
          acc.2.2.push ("/" ++ toString acc.1.size))
      else
        (acc.1, acc.2.1.push 0, acc.2.2.push m.1))
      (#[], #[], #[])
  let longTab := longInfo.1
  let idxSize := 4 + 4 * symIndex.size + (symIndex.foldl (fun a p => a + p.1.length + 1) 0)
  let pad2 (n : Nat) : Nat := if n % 2 == 0 then n else n + 1
  let start : Nat := 8
    + (if symIndex.isEmpty then 0 else 60 + pad2 idxSize)
    + (if longTab.isEmpty then 0 else 60 + pad2 longTab.size)
  let offs : Array Nat :=
    (members.foldl
      (fun (acc : Array Nat × Nat) m => (acc.1.push acc.2, acc.2 + 60 + pad2 m.2.data.size))
      (#[], start)).1
  let idx := indexBytes symIndex offs
  let mems :=
    (members.zip longInfo.2.2).foldl (fun acc p => acc ++ writeMember p.2 p.1.2.data) #[]
  ⟨arMagic
    ++ (if symIndex.isEmpty then #[] else writeMember "/" idx)
    ++ (if longTab.isEmpty then #[] else writeMember "//" longTab)
    ++ mems⟩

/-! ### c23ar -/

/-- The one-line usage message. -/
def arUsageLine : String := "usage: c23ar rcs|t|x <archive> [<member> ...]"

/-- The usage message printed on a usage error (stderr, exit status 1): the one-line usage plus
    the bug-reporting address (GNU Coding Standards §4.9 asks for it in the usage output). -/
def arUsageWithBugs : String :=
  arUsageLine ++ "\nReport bugs to: " ++ C23.Driver.bugReportUrl

/-- The `c23ar --help` output (stdout, exit status 0): a usage line, the three commands, and the
    bug-reporting address as the last line. -/
def arHelpText : String :=
  String.intercalate "\n"
    ["Usage: c23ar rcs|t|x <archive> [<member> ...]",
     "Create and inspect static archives (GNU ar format).",
     "",
     "Commands:",
     "  rcs  create <archive> from the given member files, with a GNU-style symbol",
     "       index built from the members' exported symbols",
     "  t    list the members of <archive>",
     "  x    extract every member of <archive> into the current directory",
     "",
     "Report bugs to: " ++ C23.Driver.bugReportUrl] ++ "\n"

/-- `c23ar` — a minimal `ar`: `c23ar rcs lib.a x.o …` (create, with a GNU symbol index built
    from the exported symbols of each object file), `c23ar t lib.a` (list members),
    `c23ar x lib.a` (extract all members into the current directory). `--help` and `--version`
    print the GNU-style help and version information and exit with status 0. -/
def arMain (args : List String) : IO UInt32 := do
  -- GNU Coding Standards §4.8/§4.9: immediate `--help`/`--version`, before any other argument
  -- is examined.
  if args.contains "--help" then
    IO.print arHelpText
    return 0
  if args.contains "--version" then
    IO.println (C23.Driver.versionText "c23ar")
    return 0
  if args.length < 2 then
    IO.eprintln arUsageWithBugs
    return 1
  let cmd := args[0]!
  let file := args[1]!
  let mems := args.drop 2
  match cmd with
  | "rcs" =>
    let mut syms : Array (String × Nat) := #[]
    let mut objs : Array (String × ByteArray) := #[]
    for m in mems do
      let bytes ←
        try
          pure (some (← IO.FS.readBinFile m))
        catch _ =>
          pure none
      if bytes.isNone then
        IO.eprintln s!"c23ar: cannot read {m}"
        return 1
      let bytes := bytes.getD ⟨#[]⟩
      match elfDefinedGlobals m bytes with
      | .error e => IO.eprintln s!"c23ar: {m}: {e}"; return 1
      | .ok ss =>
        for s in ss do
          syms := syms.push (s, objs.size)
      -- GNU ar stores only the file name, never the directory part (FIX-P2-MAN58)
      objs := objs.push ((System.FilePath.mk m).fileName.getD m, bytes)
    IO.FS.writeBinFile file (writeArchive objs syms)
    return 0
  | "x" =>
    match readArchive (← IO.FS.readBinFile file) with
    | .error e => IO.eprintln s!"c23ar: {e}"; return 1
    | .ok ms =>
      for (n, d) in ms do
        -- extract into the current directory only, whatever the stored name says (FIX-P2-MAN58)
        IO.FS.writeBinFile ((System.FilePath.mk n).fileName.getD n) d
      return 0
  | "t" =>
    match readArchive (← IO.FS.readBinFile file) with
    | .error e => IO.eprintln s!"c23ar: {e}"; return 1
    | .ok ms =>
      for (n, _) in ms do IO.println n
      return 0
  | _ =>
    IO.eprintln s!"c23ar: unknown command {cmd}"
    return 1

end C23.Link

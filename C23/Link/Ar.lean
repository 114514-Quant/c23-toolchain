/-
  C23.Link.Ar — static archives (`ar` format: "!<arch>\n" magic, 60-byte member headers, GNU-style
  "/" symbol index and "//" long-name table, 2-byte member alignment). Reader and writer plus the
  `c23ar` tool, which follows GNU ar: `c23ar [-]<operation>[<modifiers>] <archive> [<member> …]`
  with the operations `r` (replace/append), `q` (append), `d` (delete), `t` (list), `x` (extract)
  and `s` alone (rebuild the symbol index, like ranlib), and the modifiers `c`, `s`, `u`, `v`, `D`.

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
  constants of `C23.Driver.Options` with `c23cc`. C23AR-GNU (ELEC-791): the tool follows GNU ar
  for existing archives — `r` replaces same-named members in place and appends new ones,
  `q` appends, `d` deletes, `u` replaces only newer files, `s` alone rebuilds the index.
-/
import C23.Core.Obj
import C23.Driver.Options
import C23.Link.Ar.ElfSymbols

namespace C23.Link

/-! ### Byte helpers -/

/-- One archive member: file name, contents, and the mtime (seconds since the epoch) stored
    in its header (0 for deterministic archives, like GNU `ar D`). -/
structure ArMember where
  name : String
  data : ByteArray
  mtime : Nat := 0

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
    (acc : Array ArMember) : CResult (Array ArMember) := do
  if off ≥ d.size then return acc
  if off + 60 > d.size then fail "archive: truncated member header"
  let nameF := arField d off (off + 16)
  if d.extract (off + 58) (off + 60) != arBytes "`\n" then
    fail "archive: bad member magic"
  let some size := arParseDec (arField d (off + 48) (off + 58))
    | fail "archive: bad member size"
  if off + 60 + size > d.size then fail "archive: truncated member data"
  let data := d.extract (off + 60) (off + 60 + size)
  let mtime := (arParseDec (arField d (off + 16) (off + 28))).getD 0
  let next := off + 60 + size + (if size % 2 == 1 then 1 else 0)
  if nameF == "/" then
    arReadGo d next long acc
  else if nameF == "//" then
    arReadGo d next data acc
  else
    arReadGo d next long (acc.push { name := ← arNameOf long nameF, data := ⟨data⟩, mtime })

/-- Members of an archive, in file order; the GNU symbol index and long-name table members
    are consumed but not returned. -/
def readArchiveM (b : ByteArray) : CResult (Array ArMember) := do
  let d := b.data
  if d.extract 0 8 != arMagic then fail "archive: bad magic"
  arReadGo d 8 #[] #[]

/-- Members (name, contents) of an archive, in file order; the GNU symbol index and long-name
    table members are consumed but not returned. -/
def readArchive (b : ByteArray) : CResult (Array (String × ByteArray)) :=
  (readArchiveM b).map (fun ms => ms.map (fun m => (m.name, m.data)))

/-! ### Writer -/

/-- 60-byte member header. `mtime` is written in decimal seconds (0 = deterministic archive,
    like GNU `ar D`); uid/gid/mode are written as "0"; `size` is the unpadded member size. -/
def writeHdr (name : String) (size : Nat) (mtime : Nat) : Array UInt8 :=
  arBytes (arPad name 16 ++ arPad (toString mtime) 12 ++ arPad "0" 6 ++ arPad "0" 6
    ++ arPad "0" 8 ++ arPad (toString size) 10) ++ arBytes "`\n"

/-- One member: header + data, padded to an even length with '\n' (GNU padding byte). Short
    names are stored GNU-style as "name/"; "/"-prefixed fields (special members and "/N"
    long-name references) are kept unchanged. -/
def writeMember (m : ArMember) : ByteArray :=
  ⟨writeHdr
      (if m.name.length ≤ 15 && !m.name.startsWith "/" then m.name ++ "/" else m.name)
      m.data.size m.mtime
    ++ (if m.data.size % 2 == 0 then m.data.data else (m.data.push 0x0a).data)⟩

/-- The GNU "/" symbol index member contents: big-endian u32 count, then big-endian u32 file
    offsets of the member headers, then NUL-terminated names. -/
def indexBytes (syms : Array (String × Nat)) (offs : Array Nat) : Array UInt8 :=
  arBe32 syms.size
    ++ syms.foldl (fun a p => a ++ arBe32 (offs[p.2]?.getD 0)) #[]
    ++ syms.foldl (fun a p => a ++ arBytes p.1 ++ #[0]) #[]

/-- Write an archive. `symIndex` holds (symbol name, member index) pairs, emitted as a GNU "/"
    symbol index (omitted when empty); member names longer than 15 characters go into a "//"
    long-name table and are referenced as "/N". Each member keeps its `mtime`. -/
def writeArchiveM (members : Array ArMember) (symIndex : Array (String × Nat)) :
    ByteArray :=
  -- long-name table bytes, per-member table offset (0 = short name), per-member name field
  let longInfo : Array UInt8 × Array Nat × Array String :=
    members.foldl (fun acc m =>
      if 15 < m.name.length then
        (acc.1 ++ arBytes m.name ++ arBytes "/\n", acc.2.1.push acc.1.size,
          acc.2.2.push ("/" ++ toString acc.1.size))
      else
        (acc.1, acc.2.1.push 0, acc.2.2.push m.name))
      (#[], #[], #[])
  let longTab := longInfo.1
  let idxSize := 4 + 4 * symIndex.size + (symIndex.foldl (fun a p => a + p.1.length + 1) 0)
  let pad2 (n : Nat) : Nat := if n % 2 == 0 then n else n + 1
  let start : Nat := 8
    + (if symIndex.isEmpty then 0 else 60 + pad2 idxSize)
    + (if longTab.isEmpty then 0 else 60 + pad2 longTab.size)
  let offs : Array Nat :=
    (members.foldl
      (fun (acc : Array Nat × Nat) m => (acc.1.push acc.2, acc.2 + 60 + pad2 m.data.size))
      (#[], start)).1
  let idx := indexBytes symIndex offs
  let mems : ByteArray :=
    (members.zip longInfo.2.2).foldl
      (fun acc p => ByteArray.append acc (writeMember { p.1 with name := p.2 })) ⟨#[]⟩
  let idxMem : ByteArray :=
    if symIndex.isEmpty then ⟨#[]⟩ else writeMember { name := "/", data := ⟨idx⟩ }
  let longMem : ByteArray :=
    if longTab.isEmpty then ⟨#[]⟩ else writeMember { name := "//", data := ⟨longTab⟩ }
  ByteArray.append ⟨arMagic⟩
    (ByteArray.append idxMem (ByteArray.append longMem mems))

/-- Write an archive of `(name, contents)` members with deterministic headers (mtime 0,
    like GNU `ar D`). -/
def writeArchive (members : Array (String × ByteArray)) (symIndex : Array (String × Nat)) :
    ByteArray :=
  writeArchiveM (members.map (fun m => { name := m.1, data := m.2 })) symIndex

/-- The mtime of a file, in whole seconds (0 when it cannot be determined — e.g. for a
    nonexistent or unreadable file — which keeps archives deterministic in that edge case). -/
def arFileMtime (file : String) : IO Nat := do
  try
    let md ← System.FilePath.metadata (System.FilePath.mk file)
    return Nat.max 0 md.modified.sec.toNat
  catch _ =>
    return 0

/-- Read an existing archive's members; `none` after printing the GNU-style error when the
    file is missing or not an archive. -/
def arReadMembers (file : String) : IO (Option (Array ArMember)) := do
  if !(← (System.FilePath.mk file).pathExists) then
    IO.eprintln s!"c23ar: {file}: No such file or directory"
    return none
  match readArchiveM (← IO.FS.readBinFile file) with
  | .error e => IO.eprintln s!"c23ar: {file}: {e.msg}"; return none
  | .ok ms => return some ms

/-- GNU `r`: replace the first same-named member with each new file (in place, keeping the
    member's position) and append files with no same-named member at the end. When the same
    file name occurs twice in one command, the first occurrence replaces and later ones are
    appended — so `c23ar r lib.a a/x.o b/x.o` keeps both members. -/
def arReplace (ms : Array ArMember) (news : Array ArMember) : Array ArMember :=
  (news.foldl (fun (acc : Array ArMember × Array Bool) m =>
    -- the first original member slot with this name that no file has replaced yet
    match (List.range ms.size).find? (fun k =>
      !acc.2.getD k false && (ms.getD k { name := "", data := ⟨#[]⟩ }).name == m.name) with
    | some k => (acc.1.set! k m, acc.2.set! k true)
    | none => (acc.1.push m, acc.2)) (ms, mkArray ms.size false)).1

/-- GNU `q`: append without any duplicate check. -/
def arAppend (ms : Array ArMember) (news : Array ArMember) : Array ArMember := ms ++ news

/-- GNU `u` with `r`: keep only the new files that are strictly newer than the same-named
    member (files with no same-named member are always kept). -/
def arNewer (ms : Array ArMember) (news : Array ArMember) : Array ArMember :=
  news.filter (fun m => !ms.any (fun o => o.name == m.name && o.mtime ≥ m.mtime))

/-- GNU `d`: delete every same-named member; an error when a name matches nothing. -/
def arDelete (ms : Array ArMember) (names : List String) : CResult (Array ArMember) :=
  match names.find? (fun n => !ms.any (fun m => m.name == n)) with
  | some n => fail s!"{n} not in archive"
  | none => pure (ms.filter (fun m => !names.contains m.name))

/-- GNU `x`: the members to extract — the named ones (an error when a name matches nothing),
    or all of them when no names are given. -/
def arPick (ms : Array ArMember) (names : List String) : CResult (Array ArMember) :=
  match names.find? (fun n => !ms.any (fun m => m.name == n)) with
  | some n => fail s!"{n} not in archive"
  | none => pure (ms.filter (fun m => names.isEmpty || names.contains m.name))

/-- The GNU "/" symbol index of an archive: every global symbol defined by an ELF member,
    mapped to that member's index. Non-ELF members (which GNU ar also tolerates in an archive)
    contribute nothing. -/
def arSymIndex (ms : Array ArMember) : Array (String × Nat) :=
  (ms.foldl (fun (acc : Array (String × Nat) × Nat) m =>
    match elfDefinedGlobals m.name m.data with
    | .ok syms => (acc.1 ++ syms.map (fun s => (s, acc.2)), acc.2 + 1)
    | .error _ => (acc.1, acc.2 + 1)) (#[], 0)).1

/-- Write an archive file: members plus a freshly rebuilt GNU "/" symbol index. -/
def arWrite (file : String) (ms : Array ArMember) : IO Unit :=
  IO.FS.writeBinFile file (writeArchiveM ms (arSymIndex ms))

/-! ### c23ar -/
/-- The operation letter and the modifier letters of `c23ar`'s first argument (a leading
    `-` is optional): "-rcs" → some ('r', "cs"). -/
def arParseOp (s : String) : Option (Char × String) :=
  let s := if s.startsWith "-" then s.drop 1 else s
  match s.toList.head? with
  | some c => some (c, s.drop 1)
  | none => none

/-- The one-line usage message. -/
def arUsageLine : String := "usage: c23ar [-]<operation>[<modifiers>] <archive> [<member> ...]"

/-- The usage message printed on a usage error (stderr, exit status 1): the one-line usage plus
    the bug-reporting address (GNU Coding Standards §4.9 asks for it in the usage output). -/
def arUsageWithBugs : String :=
  arUsageLine ++ "\nReport bugs to: " ++ C23.Driver.bugReportUrl

/-- The `c23ar --help` output (stdout, exit status 0): a usage line, the operations and
    modifiers, and the bug-reporting address as the last line. -/
def arHelpText : String :=
  String.intercalate "\n"
    ["Usage: c23ar [-]<operation>[<modifiers>] <archive> [<member> ...]",
     "Create and modify static archives (GNU ar format).",
     "",
     "Operations:",
     "  r    replace same-named members in place; new members are appended at the end",
     "       (an archive that does not exist is created)",
     "  q    append members without checking for same-named members",
     "  d    delete members",
     "  t    list the members of <archive>",
     "  x    extract the members of <archive> into the current directory",
     "  s    rebuild the symbol index of <archive> (like ranlib)",
     "",
     "Modifiers:",
     "  c    create <archive> quietly (without the \"creating\" message)",
     "  v    be verbose: report every member action",
     "",
     "c23ar records each member file's mtime and writes deterministic archives only with D;",
     "the u modifier replaces only files newer than the same-named member. Archives carry a",
     "GNU \"/\" symbol index and are readable by binutils ar, nm and ranlib.",
     "",
     "Report bugs to: " ++ C23.Driver.bugReportUrl] ++ "\n"

/-- The member files of an `r`/`q` command: read, ELF-checked and named like GNU ar
    (only the file name is stored, never the directory part). -/
def arReadMemberFiles (files : List String) : IO (Option (Array ArMember)) := do
  let mut news : Array ArMember := #[]
  for f in files do
    let bytes ←
      try
        pure (some (← IO.FS.readBinFile f))
      catch _ =>
        pure none
    if bytes.isNone then
      IO.eprintln s!"c23ar: cannot read {f}"
      return none
    let bytes := bytes.getD ⟨#[]⟩
    match elfDefinedGlobals f bytes with
    | .error e => IO.eprintln s!"c23ar: {e.msg}"; return none
    | .ok _ =>
      let mt ← arFileMtime f
      news := news.push { name := (System.FilePath.mk f).fileName.getD f, data := bytes, mtime := mt }
  return some news

/-- `c23ar` — a GNU-style `ar`: `c23ar rcs lib.a x.o …` (create, with a GNU symbol index built
    from the exported symbols of each object file), `r` (replace/append), `q` (append), `d`
    (delete), `t` (list), `x` (extract), `s` (rebuild the symbol index). `--help` and
    `--version` print the GNU-style help and version information and exit with status 0. -/
def arMain (args : List String) : IO UInt32 := do
  -- GNU Coding Standards §4.8/§4.9: immediate `--help`/`--version`, before any other argument
  -- is examined.
  if args.contains "--help" then
    IO.print arHelpText
    return 0
  if args.contains "--version" then
    IO.println (C23.Driver.versionText "c23ar")
    return 0
  match args with
  | opArg :: file :: mems =>
    let some (op, modStr) := arParseOp opArg
      | do
        IO.eprintln s!"c23ar: bad operation {opArg}"
        IO.println arUsageWithBugs
        return 1
    let mods := modStr.toList
    if mods.contains 'U' then
      IO.eprintln "c23ar: U modifier not supported (c23ar archives are always deterministic)"
      return 1
    -- an unknown modifier letter is an error, like GNU ar's illegal-option diagnostic
    match mods.find? (fun c => !['c', 's', 'u', 'v', 'D'].contains c) with
    | some c =>
      IO.eprintln s!"c23ar: illegal option -- {c}"
      IO.println arUsageWithBugs
      return 1
    | none => pure ()
    let verbose := mods.contains 'v'
    let deterministic := mods.contains 'D'
    let quiet := mods.contains 'c'
    let existed ← (System.FilePath.mk file).pathExists
    if !existed && op != 'r' && op != 'q' then
      IO.eprintln s!"c23ar: {file}: No such file or directory"
      return 1
    if !existed && !quiet then
      IO.eprintln s!"c23ar: creating {file}"
    let old : Array ArMember ←
      if existed then
        match ← arReadMembers file with
        | some ms => pure ms
        | none => return 1
      else
        pure #[]
    match op with
    | 'r' | 'q' =>
      let some news ← arReadMemberFiles mems | return 1
      let news :=
        if op == 'r' && mods.contains 'u' then arNewer old news else news
      let ms := if op == 'q' then old ++ news else arReplace old news
      let ms := if deterministic then ms.map (fun m => { m with mtime := 0 }) else ms
      if verbose then
        for m in news do
          let act : Char :=
            if op == 'q' || !(old.any (fun o => o.name == m.name)) then 'a' else 'r'
          IO.println s!"{act} - {m.name}"
      arWrite file ms
      return 0
    | 'd' =>
      match arDelete old mems with
      | .error e => IO.eprintln s!"c23ar: {e.msg}"; return 1
      | .ok ms' =>
        if verbose then
          for n in mems do IO.println s!"d - {n}"
        arWrite file ms'
        return 0
    | 't' =>
      for m in old do IO.println m.name
      return 0
    | 'x' =>
      match arPick old mems with
      | .error e => IO.eprintln s!"c23ar: {e.msg}"; return 1
      | .ok pick =>
        for m in pick do
          if verbose then IO.println s!"x - {m.name}"
          -- extract into the current directory only, whatever the stored name says (FIX-P2-MAN58)
          IO.FS.writeBinFile ((System.FilePath.mk m.name).fileName.getD m.name) m.data
        return 0
    | 's' =>
      arWrite file old
      return 0
    | _ =>
      IO.eprintln s!"c23ar: unknown operation {op}"
      IO.eprintln arUsageWithBugs
      return 1
  | _ =>
    IO.eprintln arUsageWithBugs
    return 1

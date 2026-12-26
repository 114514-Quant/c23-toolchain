/-
  C23.CG.Debug — L3-DBG2 (ELEC-500 MAN110): build the DWARF type records (`C23.Debug.DType`)
  and the `TypeKey`s that name them, from the C types (`C23.QType`) that lowering
  (`IR.LowerStmt`, `-g` only) attached to functions, locals and globals.

  A key names one type record within the translation unit (the DWARF writer emits one DIE per
  key and resolves references by key, failing on an unknown key).  Keys are derived from the
  type's structure, so the same type always yields the same key:

  * base types by their gcc DWARF name (`"int"`, `"long unsigned int"`, `"_Bool"`, ...),
  * pointers `"*" ++ key`, qualified types by a `"const "` / `"volatile "` / `"restrict "` /
    `"atomic "` prefix (nested qualifiers chain: `const volatile int` → `const` → `volatile` →
    `int` records),
  * arrays `"[<elem>;<count>]"` (empty count: unknown bound / VLA),
  * records and enums by tag id: `"struct S#3"`, `"union #7"` (anonymous), `"enum E#2"` —
    recursion goes through pointer keys (`struct S#3` ↔ `"*struct S#3"`), so self-referential
    types terminate,
  * function types `"F<ret>(<params>)[...]~"` (`...` = variadic, `~` = unprototyped).

  `collect` gathers every record reachable from a list of root types (members, pointees,
  element types, parameter types, enum underlying types), in first-encounter order.
-/
import Std.Data.HashMap
import C23.Core.Types
import C23.Core.Debug
import C23.Core.IR

namespace C23.CG
open C23.Debug

/-! ## Base-type names and encodings (gcc x86-64 conventions) -/

/-- DWARF `DW_AT_name` of an integer type (gcc spelling). -/
def intName : IntKind → String
  | .bool => "_Bool"
  | .char => "char"
  | .schar => "signed char"
  | .uchar => "unsigned char"
  | .short => "short int"
  | .ushort => "short unsigned int"
  | .int => "int"
  | .uint => "unsigned int"
  | .long => "long int"
  | .ulong => "long unsigned int"
  | .llong => "long long int"
  | .ullong => "long long unsigned int"
  | .bitInt true w => s!"_BitInt({w})"
  | .bitInt false w => s!"unsigned _BitInt({w})"

/-- DWARF `DW_ATE_*` encoding of an integer type. -/
def intEnc : IntKind → Nat
  | .bool => 2                 -- DW_ATE_boolean
  | .char => 6                 -- DW_ATE_signed_char (x86-64 `char` is signed)
  | .schar => 6
  | .uchar => 8                -- DW_ATE_unsigned_char
  | k => if k.isSigned then 5 else 7   -- DW_ATE_signed / DW_ATE_unsigned

/-- DWARF `DW_AT_name` of a real floating type. -/
def floatName : FloatKind → String
  | .float => "float" | .double => "double" | .longDouble => "long double"

/-! ## Type keys -/

/-- Key of a struct/union/enum: kind, tag name (empty when anonymous) and tag-table id. -/
def tagKey (tags : TagTable) (id : Nat) : String :=
  match tags[id]? with
  | some ti =>
    let pfx := match ti.kind with | .struct => "struct " | .union => "union " | .enum => "enum "
    pfx ++ ti.name.getD "" ++ "#" ++ toString id
  | none => "tag#" ++ toString id

/-- Qualifier prefixes, outermost first (`const volatile int` → `"const volatile int"`). -/
def qualsKey (q : Quals) (k : String) : String :=
  (if q.const then "const " else "") ++ (if q.volatile then "volatile " else "") ++
  (if q.restrict then "restrict " else "") ++ (if q.atomic then "atomic " else "") ++ k

/-- Strip the outermost qualifier, with its DWARF tag (`qualified` DIEs chain). -/
def qualStep (q : Quals) : Option (Nat × Quals) :=
  if q.const then some (tagConst, { q with const := false })
  else if q.volatile then some (tagVolatile, { q with volatile := false })
  else if q.restrict then some (tagRestrict, { q with restrict := false })
  else if q.atomic then some (tagAtomic, { q with atomic := false })
  else none

/-! ## Typedef keys (L3-DBG3-TYPEDEF2, ELEC-500 MAN121) -/

/-- The key of the typedef-table entry with index `i`: the name plus the table index, so
    same-name typedefs of different types (a block-scope `typedef int T;` shadowing a
    file-scope `typedef char T;`) get distinct DIEs and never overwrite each other. -/
def tdKey (i : Nat) (nm : String) : String := nm ++ "#T" ++ toString i

/-- The table entry a named use resolves to: the first entry with the same name whose
    underlying C type is the use's (the qualifiers live on the use site). -/
def tdMatch (tds : List (String × QType)) (nm : String) (t : QType) : Option Nat :=
  tds.findIdx? (fun p => p.1 == nm && p.2.ty == t.ty)

/-- The extra cv-qualifiers a use of a typedef adds on top of the typedef's own. -/
def qualsMinus (a b : Quals) : Quals :=
  { const := a.const && !b.const, volatile := a.volatile && !b.volatile,
    restrict := a.restrict && !b.restrict, atomic := a.atomic && !b.atomic }

/-- The key of the qualifier chain over the typedef DIE `i` for the extra qualifiers `q`
    (the chain bottoms out at the typedef's own DIE). -/
partial def tdChainKey (i : Nat) (nm : String) (q : Quals) : String :=
  match qualStep q with
  | some (tag, q') => "q" ++ toString tag ++ "T" ++ tdChainKey i nm q'
  | none => tdKey i nm

/-- The qualifier-chain records over the typedef DIE `i` for the extra qualifiers `q`
    (outermost first; the innermost record points at the typedef's own DIE). -/
partial def tdQualRecords (i : Nat) (nm : String) (q : Quals) : List (TypeKey × DType) :=
  match qualStep q with
  | some (tag, q') =>
    (tdChainKey i nm q, .qualified tag (some (tdChainKey i nm q'))) :: tdQualRecords i nm q'
  | none => []

mutual

/-- Key of a (possibly qualified) type. -/
partial def keyOf (tags : TagTable) (t : QType) : String :=
  qualsKey t.quals (baseKey tags t.ty)

/-- Key of a (possibly qualified) type at a named use (L3-DBG3-TYPEDEF2): a declaration
    that spells the typedef name `n` refers to the typedef's DIE (its extra cv-qualifiers
    chained on top), so `whatis` reports the typedef name; the plain structural key when no
    typedef-table entry of that name has the use's underlying C type. -/
partial def keyOfTd (tags : TagTable) (tds : List (String × QType)) (n : Option String)
    (t : QType) : String :=
  match n with
  | none => keyOf tags t
  | some nm =>
    match tdMatch tds nm t with
    | some i =>
      if Quals.subset tds[i]!.2.quals t.quals then
        tdChainKey i nm (qualsMinus t.quals tds[i]!.2.quals)
      else
        keyOf tags t
    | none => keyOf tags t

/-- Key of an unqualified type. -/
partial def baseKey (tags : TagTable) (c : CType) : String :=
  match c with
  | .void => "void"
  | .int k => intName k
  | .float k => floatName k
  | .complex k => "_Complex " ++ floatName k
  | .decimal k => k.name
  | .nullptrT => "decltype(nullptr)"
  | .pointer to => "*" ++ keyOf tags to
  | .array e len => "[" ++ keyOf tags e ++ ";" ++
      (match len with
        | .known n => toString n
        -- L3-DBG3-DIE: a VLA's `ArrayLen.vla` id comes from Sema's TU-global counter
        -- (`nextUniq`), so it is unique per *declaration*: putting it in the key gives
        -- every VLA declaration its own array record, whose subrange can then name that
        -- declaration's artificial length variable (two VLAs of the same element type
        -- must not share one DIE with one `DW_AT_count`).
        | .vla id => "?" ++ toString id
        | _ => "") ++ "]"
  | .func r ps va proto => "F" ++ keyOf tags r ++ "(" ++
      String.intercalate "," (ps.map (keyOf tags)) ++ ")" ++
      (if va then "[...]" else "") ++ (if proto then "" else "~")
  | .struct id | .union id | .enum id => tagKey tags id

/-- The `DType` record for `t` (its key is `keyOf tags t`). -/
partial def dtypeOf (tags : TagTable) (tds : List (String × QType))
    (mtn : List (TagId × List (Option String))) (t : QType) : DType :=
  match t.quals with
  | q => match qualStep q with
    | some (tag, q') => .qualified tag (some (keyOf tags (QType.mk t.ty q')))
    | none => match t.ty with
      | .void => .base "void" 0 0
      | .int k => .base (intName k) k.size (intEnc k)
      | .float k => .base (floatName k) k.size 4
      | .complex k => .base ("_Complex " ++ floatName k) (2 * k.size) 3
      | .decimal k => .base k.name k.size 0x0f
      | .nullptrT => .base "decltype(nullptr)" 8 7
      | .pointer to => .pointer (match to.ty with
          | .void => none | _ => some (keyOf tags to))
      | .array e len => .array (keyOf tags e) (match len with
          | .known n => some n | _ => none)
      | .func r ps va proto => .func
          (match r.ty with | .void => none | _ => some (keyOf tags r))
          (ps.map (keyOf tags)) va proto
      | .struct k => recDType tags tds mtn k
      | .union k => recDType tags tds mtn k
      | .enum k => enumDType tags k

/-- `DType.struct` for the record with tag id `id`. -/
partial def recDType (tags : TagTable) (tds : List (String × QType))
    (mtn : List (TagId × List (Option String))) (id : Nat) : DType :=
  match tags[id]? with
  | some ti =>
    let mtns := (mtn.lookup id).getD []
    let ms := (ti.members.zip (List.range ti.members.length)).filterMap (fun p =>
      let j := p.2
      let m := p.1
      let k := match mtns[j]? with
        | some (some nm) => keyOfTd tags tds (some nm) m.ty
        | _ => keyOf tags m.ty
      match m.name with
      | some n => some (C23.Debug.Member.mk n k m.offset
          (match m.bitField with | some bf => bf.width | none => 0)
          (match m.bitField with | some bf => 8 * bf.storageOffset + bf.bitOffset | none => 0))
      | none =>
        -- L3-DBG3-DIE (F1): C11 anonymous struct/union members and unnamed
        -- non-zero-width bit-fields stay in the record as unnamed members (gcc emits
        -- an unnamed `DW_TAG_member` with the anonymous record's type, so gdb can
        -- resolve `o.i` / `o.pt.x`); only padding (`int :0`) is dropped.
        match m.bitField with
        | some bf => if bf.width == 0 then none
          else some (C23.Debug.Member.mk "" k m.offset bf.width
              (8 * bf.storageOffset + bf.bitOffset))
        | none => some (C23.Debug.Member.mk "" k m.offset 0 0))
    .struct (match ti.kind with | .union => true | _ => false) ti.name ti.size ti.complete ms
  | none => .struct false none 0 false []

/-- `DType.enum` for the enum with tag id `id`. -/
partial def enumDType (tags : TagTable) (id : Nat) : DType :=
  match tags[id]? with
  | some ti =>
    .enum ti.name ti.size
      (ti.enumUnderlying.map (fun k => intName k)) ti.enumerators
  | none => .enum none 0 none []
end

/-! ## Reachable type records -/

/-- Children of `t` whose records the DWARF writer needs (pointee, element, return and
    parameter types, member types, enum underlying type, inner qualified type). -/
def kidsOf (tags : TagTable) (t : QType) : List QType :=
  match t.quals with
  | q => match qualStep q with
    | some (_, q') => [QType.mk t.ty q']
    | none => match t.ty with
      | .pointer to => [to]
      | .array e _ => [e]
      | .func r ps _ _ => (match r.ty with | .void => [] | _ => [r]) ++ ps
      | .struct id | .union id =>
          (tags[id]?.map (fun ti => ti.members.map (fun m => m.ty))).getD []
      | .enum id => match tags[id]?.bind (fun ti => ti.enumUnderlying) with
          | some k => [QType.mk (.int k) {}]
          | none => []
      | _ => []

/-- Every record reachable from `roots`, first-encounter order (deterministic: the
    traversal is a stable worklist, and a record is inserted before its children are
    expanded, so pointer-to-self records terminate). -/
partial def collect (tags : TagTable) (tds : List (String × QType))
    (mtn : List (TagId × List (Option String))) (roots : List QType) :
    Array (TypeKey × DType) :=
  go roots (#[] : Array (TypeKey × DType)) ({} : Std.HashMap String Bool)
where
  go (ts : List QType) (acc : Array (TypeKey × DType)) (seen : Std.HashMap String Bool) :
      Array (TypeKey × DType) :=
    match ts with
    | [] => acc
    | t :: rest =>
      let k := keyOf tags t
      if seen.contains k then go rest acc seen
      else
        let seen := seen.insert k true
        let acc := acc.push (k, dtypeOf tags tds mtn t)
        go (kidsOf tags t ++ rest) acc seen

/-! ## Typedef DIEs (L3-DBG3-TYPEDEF2) -/

/-- The index of the latest earlier typedef entry with the same underlying C type and
    cv-qualifiers as entry `i` (a `typedef X Y;` chain declares Y through X's name — the
    latest such entry is the one the declaration spelled). -/
def tdTargetIdx (tds : List (String × QType)) (i : Nat) : Option Nat :=
  ((tds.take i).zip (List.range i)).filter
    (fun p => p.1.2.ty == tds[i]!.2.ty && p.1.2.quals.cvrEq tds[i]!.2.quals)
  |>.getLast? |>.map (·.2)

/-- The key a used typedef DIE's `DW_AT_type` points at: the chain target's DIE when the
    entry's underlying type is itself spelled by an earlier typedef, else the type's own
    record. -/
def tdTargetKey (tags : TagTable) (tds : List (String × QType)) (i : Nat) : String :=
  match tdTargetIdx tds i with
  | some j => tdKey j tds[j]!.1
  | none => keyOf tags tds[i]!.2

/-- Every named use in the module: `(typedef name, use type)` pairs from locals, params,
    function return types, globals and record members. -/
def namedUses (m : IR.Module) : List (String × QType) :=
  m.funcs.toList.flatMap (fun f =>
    f.dbgVars.toList.filterMap (fun d => d.tyName.map (fun n => (n, d.ty))) ++
    match f.dbgRetTyName with
      | some n => match f.dbgTy with
        | some ty => match ty.ty with
          | .func r _ _ _ => [(n, r)]
          | _ => []
        | none => []
      | none => []) ++
  m.globals.toList.filterMap (fun g =>
    match g.dbgTyName, g.dbgTy with
    | some n, some ty => some (n, ty)
    | _, _ => none) ++
  m.dbgMemberTyNames.flatMap (fun (id, ns) =>
    match m.dbgTags[id]? with
    | some ti => (ti.members.zip ns).filterMap (fun p =>
        match p.2 with | some n => some (n, p.1.ty) | none => none)
    | none => [])

/-- Which typedef-table entries the module's named uses refer to (transitively: a used
    entry's chain target is needed as its `DW_AT_type`). -/
def tdUsed (tds : List (String × QType)) (uses : List (String × QType)) : Array Bool :=
  Id.run do
    let mut used := (List.replicate tds.length false).toArray
    for i in [0:tds.length] do
      let e := tds[i]!
      if uses.any (fun p => p.1 == e.1 && p.2.ty == e.2.ty) then
        used := used.setIfInBounds i true
    for k in [0:tds.length] do
      let i := tds.length - 1 - k
      if used[i]! then
        match tdTargetIdx tds i with
        | some j => used := used.setIfInBounds j true
        | none => pure ()
    return used

/-- The `DW_TAG_typedef` records (and their qualifier chains) for the table entries the
    module uses.  The locked MAN121 table carries no source location, so the DIEs carry
    `DW_AT_name` + `DW_AT_type` only. -/
def typedefRecords (tags : TagTable) (tds : List (String × QType))
    (uses : List (String × QType)) : Array (TypeKey × DType) :=
  let used := tdUsed tds uses
  let trecs : List (TypeKey × DType) :=
    (List.range tds.length).filterMap (fun i =>
      if used[i]! then
        some (tdKey i tds[i]!.1, DType.typedef tds[i]!.1 (some (tdTargetKey tags tds i)))
      else none)
  let qrecs : List (TypeKey × DType) :=
    uses.flatMap (fun u =>
      match tdMatch tds u.1 u.2 with
      | some i =>
        if Quals.subset tds[i]!.2.quals u.2.quals then
          tdQualRecords i u.1 (qualsMinus u.2.quals tds[i]!.2.quals)
        else []
      | none => [])
  (trecs ++ qrecs).toArray

/-- The subprogram type record for a function whose return type is spelled with a typedef
    name: the `DType.func` record with the substituted return key (L3-DBG3-TYPEDEF2). -/
def funcTypeTd (tags : TagTable) (tds : List (String × QType)) (rn : Option String)
    (t : QType) : Option (String × DType) :=
  match t.ty with
  | .func r ps va proto =>
    let rk := keyOfTd tags tds rn r
    some ("F" ++ rk ++ "(" ++ String.intercalate "," (ps.map (keyOf tags)) ++ ")" ++
      (if va then "[...]" else "") ++ (if proto then "" else "~"),
      .func (match r.ty with | .void => none | _ => some rk) (ps.map (keyOf tags)) va proto)
  | _ => none

/-! ## Source-file table (L3-DBG3-LINE) -/

/-- Every distinct non-empty source file named by the module's debug locations: the main
    file first, then first-appearance order over globals, functions and statement
    locations.  This is the `.file` table shared by the assembler and the DWARF line
    program: file number `n` (1-based) is `tbl[n-1]`. -/
def dbgFiles (m : IR.Module) : Array String :=
  go (#[] : Array String)
    (m.srcFile :: (m.globals.toList.map (fun g => g.loc.file) ++
      m.funcs.toList.map (fun f => f.loc.file) ++
      m.funcs.toList.flatMap (fun f =>
        f.blocks.toList.flatMap (fun b =>
          b.insts.toList.filterMap (fun i =>
            match i with
            | .dbgLoc l => some l.file
            | _ => none)))))
where
  go (acc : Array String) (fs : List String) : Array String :=
    match fs with
    | [] => acc
    | f :: rest =>
      if f == "" || acc.contains f then go acc rest else go (acc.push f) rest

/-- The 1-based `.file` number of `f` in table `tbl` (unknown or empty names fall back to
    1, the main file). -/
def dbgFileNo (tbl : Array String) (f : String) : Nat :=
  (tbl.findIdx? (· == f)).getD 0 + 1


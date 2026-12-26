/-
  C23.Sema.LintFormat — the -Wformat family (phase 2, task PH2-WARN-FORMAT).

  GCC-style checking of printf/scanf/strftime format strings against the variadic arguments
  at call sites, on the typed AST.  `Sema.Main.analyzeDiags` appends this pass after
  `Sema.Lint.lintTU`.  Recognized:

  * the printf / scanf / strftime families of the standard library, by name, when the callee
    is not defined in this translation unit (libc implementation files must not check
    themselves);
  * functions carrying a `format` attribute (`TUnit.formats`, filled by `Sema.Attr`).

  The format argument must be a string literal (`TExpr.strLit`; the code units live in the
  identically named `TGlobal`, little-endian, zero-terminated).  Checked per conversion:
  unknown conversion characters, missing conversion type, argument types (after default
  argument promotions for printf, exact pointer types for scanf) and argument count.
  Family diagnostics: `-Wformat`, `-Wformat-extra-args`, `-Wformat-zero-length` (all in
  `-Wall`), `-Wformat-security` and `-Wformat-nonliteral` (explicit only).  `-Wno-format`
  disables the whole family; `-Werror=format` promotes it.  Every diagnostic goes through
  `WarnOpts.diag?`.
-/
import C23.Core.TAST
import C23.Core.LangOpts

namespace C23.Sema
open C23.TAST

/-! ## Recognized format functions -/

/-- Format archetype: which conversion set and which argument rules apply. -/
inductive Arch where
  | printf
  | scanf
  | strftime
  | strfmon
  deriving Repr, BEq, DecidableEq, Inhabited

/-- The family name GCC uses in diagnostics (e.g. "zero-length printf format string"). -/
def Arch.name : Arch → String
  | .printf => "printf"
  | .scanf => "scanf"
  | .strftime => "strftime"
  | .strfmon => "strfmon"

/-- A recognized format function: archetype, wide (`wchar_t` format string), index of the
    format argument and of the first variadic argument (0-based; `none` = no varargs). -/
structure FmtFn where
  arch : Arch
  wide : Bool
  fmtIdx : Nat
  firstVar : Option Nat
  deriving Inhabited

/-- The standard-library format functions, recognized by name. -/
def byName : List (String × FmtFn) :=
  [ ("printf",   ⟨.printf, false, 0, some 1⟩),
    ("fprintf",  ⟨.printf, false, 1, some 2⟩),
    ("dprintf",  ⟨.printf, false, 1, some 2⟩),
    ("sprintf",  ⟨.printf, false, 1, some 2⟩),
    ("snprintf", ⟨.printf, false, 2, some 3⟩),
    ("vprintf",  ⟨.printf, false, 0, none⟩),
    ("vfprintf", ⟨.printf, false, 1, none⟩),
    ("vdprintf", ⟨.printf, false, 1, none⟩),
    ("vsprintf", ⟨.printf, false, 1, none⟩),
    ("vsnprintf", ⟨.printf, false, 2, none⟩),
    ("wprintf",  ⟨.printf, true, 0, some 1⟩),
    ("fwprintf", ⟨.printf, true, 1, some 2⟩),
    ("swprintf", ⟨.printf, true, 2, some 3⟩),
    ("vwprintf", ⟨.printf, true, 0, none⟩),
    ("vfwprintf", ⟨.printf, true, 1, none⟩),
    ("vswprintf", ⟨.printf, true, 2, none⟩),
    ("scanf",    ⟨.scanf, false, 0, some 1⟩),
    ("fscanf",   ⟨.scanf, false, 1, some 2⟩),
    ("sscanf",   ⟨.scanf, false, 1, some 2⟩),
    ("vscanf",   ⟨.scanf, false, 0, none⟩),
    ("vsscanf",  ⟨.scanf, false, 1, none⟩),
    ("vfscanf",  ⟨.scanf, false, 1, none⟩),
    ("wscanf",   ⟨.scanf, true, 0, some 1⟩),
    ("fwscanf",  ⟨.scanf, true, 1, some 2⟩),
    ("swscanf",  ⟨.scanf, true, 1, some 2⟩),
    ("vwscanf",  ⟨.scanf, true, 0, none⟩),
    ("vswscanf", ⟨.scanf, true, 1, none⟩),
    ("vfwscanf", ⟨.scanf, true, 1, none⟩),
    ("strftime", ⟨.strftime, false, 2, none⟩),
    ("wcsftime", ⟨.strftime, true, 2, none⟩),
    ("strfmon",  ⟨.strfmon, false, 2, some 3⟩) ]

/-- `format` attribute (`TUnit.formats`) as a recognized function.  Indices are 1-based
    (GCC convention); `firstArg = 0` means no variadic arguments. -/
def attrFn (a : FormatAttr) : Option FmtFn :=
  let arch : Arch := match a.archetype with
    | "printf" => .printf
    | "scanf" => .scanf
    | "strftime" => .strftime
    | "strfmon" => .strfmon
    | _ => .printf
  if a.fmtIndex == 0 then none
  else some { arch := arch, wide := false, fmtIdx := a.fmtIndex - 1,
              firstVar := if a.firstArg == 0 then none else some (a.firstArg - 1) }

/-- Look up a callee: a `format` attribute wins, else the name table (only when the callee
    is not defined in this translation unit). -/
def fnOf (tu : TUnit) (name : String) : Option FmtFn :=
  match tu.formats.find? (·.func == name) with
  | some a => attrFn a
  | none =>
    if tu.funcs.any (·.name == name) then none
    else byName.lookup name

/-! ## Conversion directives -/

/-- Length modifier of a conversion (`%hhd`, `%ld`, C23 `%w32d`/`%wf64d`, ...). -/
inductive LenMod where
  | none
  | hh | h
  | l | ll
  | j | z | t
  | L | q
  | w (width : Nat) (fast : Bool)
  /-- Decimal floating `%H`/`%D`/`%DD` (`_Decimal32`/`_Decimal64`/`_Decimal128`; FIX-P2-MAN103). -/
  | H | D | DD
  deriving Repr, BEq, DecidableEq, Inhabited

/-- Spelling of a length modifier, for reconstructing the conversion in messages. -/
def LenMod.name : LenMod → String
  | .none => ""
  | .hh => "hh"
  | .h => "h"
  | .l => "l"
  | .ll => "ll"
  | .j => "j"
  | .z => "z"
  | .t => "t"
  | .L => "L"
  | .q => "q"
  | .w width fast => "w" ++ (if fast then "f" else "") ++ toString width
  | .H => "H"
  | .D => "D"
  | .DD => "DD"

/-- The integer kind a length modifier denotes (unpromoted). -/
def intKindOf : LenMod → IntKind
  | .none => .int
  | .hh => .schar
  | .h => .short
  | .l | .j | .z | .t | .L | .q => .long
  | .H | .D | .DD => .int
  | .ll => .llong
  | .w w _ => match w with
    | 8 => .schar
    | 16 => .short
    | 32 => .int
    | _ => .long

/-- One parsed conversion specification. -/
structure Dir where
  /-- The directive as written, e.g. `%08.3lf`. -/
  spec : String
  conv : Char
  flags : String
  width : String
  prec : String
  len : LenMod
  /-- scanf `*` (suppressed conversion): consumes no argument. -/
  supp : Bool

/-- Characters from `i` while `p` holds, and the index after them. -/
def takeWhile (u : Array Char) (i : Nat) (p : Char → Bool) : String × Nat :=
  let l := (u.toList.drop i).takeWhile p
  (String.mk l, i + l.length)

def lenOf? (s : String) : Option LenMod :=
  match s with
  | "" => some .none
  | "h" => some .h
  | "hh" => some .hh
  | "l" => some .l
  | "ll" => some .ll
  | "j" => some .j
  | "z" => some .z
  | "t" => some .t
  | "L" => some .L
  | "q" => some .q
  | "H" => some .H
  | "D" => some .D
  | "DD" => some .DD
  | _ => none

/-- Parse the directive starting after `%` at `i0`; `none` when the conversion is missing.
    The decimal length modifiers `H`/`D`/`DD` exist only in printf/scanf formats (in strftime
    `%H`/`%D` are conversions). -/
def parseDir (dec : Bool) (u : Array Char) (i0 : Nat) : Option (Dir × Nat) :=
  let (flags, i1) := takeWhile u i0 (fun c => "#0- + '".contains c)
  let (width, i2) :=
    if u[i1]? == some '*' then ("*", i1 + 1)
    else takeWhile u i1 (·.isDigit)
  let (prec, i3) :=
    if u[i2]? == some '.' then
      if u[i2 + 1]? == some '*' then (".*", i2 + 2)
      else
        let (d, i) := takeWhile u (i2 + 1) (·.isDigit)
        ("." ++ d, i)
    else ("", i2)
  let (len, i4) :=
    if u[i3]? == some 'w' then
      let fast := u[i3 + 1]? == some 'f'
      let (d, i) := takeWhile u (if fast then i3 + 2 else i3 + 1) (·.isDigit)
      (d.toNat?.map (LenMod.w · fast), i)
    else
      let (ls, i) := takeWhile u i3 (fun c => "hljqztL".contains c || (dec && "HD".contains c))
      (lenOf? ls, i)
  match u[i4]? with
  | none => none
  | some c =>
    let len := len.getD LenMod.none
    some ({ spec := "%" ++ flags ++ width ++ prec ++ len.name ++ String.singleton c,
            conv := c, flags := flags, width := width, prec := prec, len := len,
            supp := width == "*" }, i4 + 1)

/-! ## Expected argument types -/

/-- Default argument promotions of an integer kind (§6.3.1.1). -/
def promoteI (k : IntKind) : IntKind :=
  match k with
  | .bool | .char | .schar | .uchar | .short | .ushort => .int
  | _ => k

/-- GCC's spelling of an integer type. -/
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
  | .bitInt _ w => "_BitInt(" ++ toString w ++ ")"

/-- GCC spelling of a floating type. -/
def floatName : FloatKind → String
  | .float => "float"
  | .double => "double"
  | .longDouble => "long double"

def tagName (tags : TagTable) (kind : String) (tag : TagId) : String :=
  let name := match tags[tag]? with
    | some ti => ti.name.getD "<anonymous>"
    | none => "<anonymous>"
  kind ++ " " ++ name

/-- GCC-style spelling of a (qualified) type, for diagnostics. -/
partial def tyName (tags : TagTable) : QType → String
  | .mk t q =>
    match t with
    | .void => "void"
    | .nullptrT => "nullptr_t"
    | .int k => intName k
    | .float k => floatName k
    | .complex k => "complex " ++ floatName k
    | .decimal k => k.name
    | .array el len =>
      let n := match len with | .known n => toString n | _ => ""
      tyName tags el ++ " [" ++ n ++ "]"
    | .func ret ps _ _ =>
      let ps := ps.map (tyName tags)
      tyName tags ret ++ " (" ++ String.intercalate ", " ps ++ ")"
    | .pointer pe =>
      let const := if q.const then " const" else ""
      match pe with
      | .mk (.array el len) _ =>
        let n := match len with | .known n => toString n | _ => ""
        tyName tags el ++ " (*)[" ++ n ++ "]"
      | .mk (.func ret ps _ _) _ =>
        let ps := ps.map (tyName tags)
        tyName tags ret ++ " (*)(" ++ String.intercalate ", " ps ++ ")"
      | _ =>
        let s := tyName tags pe
        let star := if s.endsWith "*" then "*" else " *"
        s ++ star ++ const
    | .struct tag => tagName tags "struct" tag
    | .union tag => tagName tags "union" tag
    | .enum tag => tagName tags "enum" tag

/-- Size of an integer/enum type, for integer-conversion matching. -/
def intSizeOf (tags : TagTable) (t : CType) : Option Nat :=
  match t with
  | .int k => some k.size
  | .enum tag => match tags[tag]? with
    | some ti => ti.enumUnderlying.map IntKind.size
    | none => none
  | _ => none

/-- Does an argument of type `a` match an expected type `e`?  Integer conversions match by
    size (signedness is `-Wformat-signedness`, not implemented); pointers match by
    size (signedness is `-Wformat-signedness`, not implemented); pointers match by pointee
    (unqualified), with `void*` and `nullptr` accepted for any pointer. -/
def argOk (tags : TagTable) (a e : QType) : Bool :=
  if a.ty == e.ty then true
  else match e.ty, a.ty with
  | .int k, _ => intSizeOf tags a.ty == some k.size
  | .pointer pe, .pointer pa =>
    let pe := pe.ty; let pa := pa.ty
    pe == pa || pe == .void || pa == .void ||
    (match intSizeOf tags pe, intSizeOf tags pa with
     | some x, some y => x == y
     | _, _ => false)
  | .pointer _, .nullptrT => true
  | _, _ => false

/-! ## Expected argument types of the conversions -/

/-- `T` as a qualified type. -/
def intTy (k : IntKind) : QType := .mk (.int k) Quals.none
def floatTy (k : FloatKind) : QType := .mk (.float k) Quals.none
def decTy (k : DecKind) : QType := .mk (.decimal k) Quals.none
def ptrTy (pe : QType) : QType := .mk (.pointer pe) Quals.none
def voidPtrTy : QType := ptrTy (.mk .void Quals.none)

/-- Conversion characters that consume no argument. -/
def noArgConv (c : Char) : Bool := "m%".contains c

/-- Conversion characters valid for an archetype. -/
def validConv : Arch → Char → Bool
  | .printf, c => "diouxXbcspAaEeFfGgn%m".contains c
  | .scanf, c => "cs[pdiouxXaAeEfgGn%".contains c
  | .strfmon, _ => true
  | .strftime, c => "aAbBcCdDeFgGhHIjmMprRStTuUVwWxXyYzZ%".contains c

/-- The (promoted) argument type a printf conversion expects, with its GCC spelling. -/
def printfExpected (wide : Bool) (d : Dir) : Option (QType × String) :=
  let intE (uns : Bool) : QType × String :=
    let ku := if uns then (intKindOf d.len).toUnsigned else intKindOf d.len
    -- printf arguments are default-promoted, and GCC names the promoted type
    (intTy (promoteI ku), intName (promoteI ku))
  match d.conv with
  | 'd' | 'i' => some (intE false)
  | 'o' | 'u' | 'x' | 'X' | 'b' => some (intE true)
  | 'c' => some (intTy .int, "int")
  | 's' =>
    let wc := if d.len == .h then false else (wide || d.len == .l)
    some (if wc then ptrTy (intTy .int) else ptrTy (intTy .char),
          if wc then "wchar_t *" else "char *")
  | 'p' => some (voidPtrTy, "void *")
  | 'n' =>
    let k := intKindOf d.len
    some (ptrTy (intTy k), intName k ++ " *")
  | _ =>
    match d.len with
    | .H => some (decTy .d32, "_Decimal32")    -- decimal arguments are not default-promoted
    | .D => some (decTy .d64, "_Decimal64")
    | .DD => some (decTy .d128, "_Decimal128")
    | _ => some (if d.len == .L then floatTy .longDouble else floatTy .double,
                 if d.len == .L then "long double" else "double")

/-- The argument type a scanf conversion expects (a pointer, unpromoted). -/
def scanfExpected (wide : Bool) (d : Dir) : Option (QType × String) :=
  let ptrE (t : QType) (s : String) : QType × String := (ptrTy t, s ++ " *")
  match d.conv with
  | 'd' | 'i' => some (ptrE (intTy (intKindOf d.len)) (intName (intKindOf d.len)))
  | 'o' | 'u' | 'x' | 'X' =>
    some (ptrE (intTy (intKindOf d.len).toUnsigned) (intName (intKindOf d.len).toUnsigned))
  | 'c' | 's' | '[' =>
    let wc := if d.len == .h then false else (wide || d.len == .l)
    some (if wc then ptrE (intTy .int) "wchar_t" else ptrE (intTy .char) "char")
  | 'p' => some (voidPtrTy, "void *")
  | _ =>
    match d.len with
    | .H => some (ptrTy (decTy .d32), "_Decimal32 *")
    | .D => some (ptrTy (decTy .d64), "_Decimal64 *")
    | .DD => some (ptrTy (decTy .d128), "_Decimal128 *")
    | _ =>
      let fk : FloatKind := if d.len == .L then .longDouble else if d.len == .l then .double else .float
      some (ptrTy (floatTy fk), floatName fk ++ " *")

/-- What type the conversion expects, if its archetype checks argument types. -/
def expectedOf (arch : Arch) (wide : Bool) (d : Dir) : Option (QType × String) :=
  if arch == .printf then printfExpected wide d
  else if arch == .scanf then scanfExpected wide d
  else none

/-! ## One call site -/

/-- Checking state for one call. -/
structure St where
  tags : TagTable
  opts : LangOpts
  loc : SrcLoc
  fn : FmtFn
  /-- Remaining variadic arguments. -/
  vars : List TExpr
  used : Nat := 0
  diags : Array Diag := #[]

/-- The 1-based number of the next variadic argument. -/
def St.nextArgNo (st : St) : Nat := st.fn.firstVar.getD 0 + st.used + 1

/-- Take the next variadic argument, if any. -/
def St.takeVar (st : St) : Option (TExpr × Nat × St) :=
  match st.vars with
  | [] => none
  | a :: rest => some (a, st.nextArgNo, { st with vars := rest, used := st.used + 1 })

/-- Record a diagnostic unless the whole family is disabled by `-Wno-format`. -/
def St.warn (st : St) (flag : String) (msg : String) : St :=
  match st.opts.warn.diag? flag st.loc msg with
  | some d => { st with diags := st.diags.push d }
  | none => st

/-- Check the `*` field-width/precision argument of a printf conversion. -/
def starArg (st : St) (d : Dir) : St :=
  match st.takeVar with
  | none => st.warn "format" s!"format '{d.spec}' expects a matching 'int' argument"
  | some (a, n, st2) =>
    if argOk st2.tags a.ty (intTy .int) then st2
    else st2.warn "format"
          s!"format '{d.spec}' expects argument of type 'int', but argument {n} has type '{tyName st2.tags a.ty}'"

/-- Check one conversion against its argument (if any). -/
def checkArg (st : St) (d : Dir) : St :=
  if d.conv == '%' then st
  else if !(validConv st.fn.arch d.conv) then
    st.warn "format" s!"unknown conversion type character '{d.conv}' in format"
  else if st.fn.firstVar.isNone then st  -- v-variants / strftime: no arguments to check
  else if st.fn.arch == .scanf && d.supp then st  -- scanf `%*d`: no argument
  else
    let st := if st.fn.arch == .printf && d.width == "*" then starArg st d else st
    let st := if st.fn.arch == .printf && d.prec == "*" then starArg st d else st
    match st.takeVar with
    | none =>
      match expectedOf st.fn.arch st.fn.wide d with
      | some (_, tn) => st.warn "format" s!"format '{d.spec}' expects a matching '{tn}' argument"
      | none => st.warn "format" "too few arguments for format"
    | some (a, n, st2) =>
      match expectedOf st2.fn.arch st2.fn.wide d with
      | none => st2
      | some (t, tn) =>
        if argOk st2.tags a.ty t then st2
        else st2.warn "format"
              s!"format '{d.spec}' expects argument of type '{tn}', but argument {n} has type '{tyName st2.tags a.ty}'"

/-- Walk the format string, checking every conversion. -/
partial def scan (st : St) (u : Array Char) (i : Nat) : St :=
  if i ≥ u.size then st
  else if u[i]! != '%' then scan st u (i + 1)
  else match parseDir (st.fn.arch == .printf || st.fn.arch == .scanf) u (i + 1) with
    | none => st.warn "format" "conversion lacks type at end of format"
    | some (d, j) => scan (checkArg st d) u j

/-- The string literal behind a format argument, if it is one. -/
partial def fmtLiteral (e : TExpr) : Option String :=
  match e.kind with
  | .strLit sym => some sym
  | .cast _ x => fmtLiteral x
  | _ => none

/-- Code units of the string literal object `sym` (little-endian, without the terminator);
    `none` when the object is missing or not initialized from bytes. -/
def decodeUnits (tu : TUnit) (sym : String) : Option (Array Nat) :=
  match tu.globals.find? (·.name == sym) with
  | none => none
  | some g =>
    match g.init with
    | some items =>
      let b : Array UInt8 := items.foldl (fun acc d =>
        match d with
        | .bytes bs => acc ++ bs
        | .zero n => acc ++ (List.range n).toArray.map (fun _ => (0 : UInt8))
        | .addr _ _ _ => acc) #[]
      let sz : Nat := match g.ty.ty with
        | .array (.mk (.int k) _) _ => k.size
        | _ => 1
      if sz == 0 then some #[] else
      let n := b.size / sz
      let units := (List.range n).foldl (fun acc i =>
        let u := (List.range sz).foldl (fun s j => s + b[sz * i + j]!.toNat * (2 ^ (8 * j))) 0
        if u == 0 then acc else acc.push u) #[]
      some units
    | none => none

/-- Check one call: the format argument must be a literal; then scan it. -/
def checkCall (tu : TUnit) (opts : LangOpts) (loc : SrcLoc) (fn : FmtFn) (args : List TExpr) :
    Array Diag :=
  match args.drop fn.fmtIdx with
  | [] => #[]
  | fa :: _ =>
    match fmtLiteral fa with
    | none =>
      if fn.firstVar.isSome && !(args.drop (fn.firstVar.getD 0)).isEmpty then
        match opts.warn.diag? "format-nonliteral" loc "format not a string literal, argument types not checked" with
        | some d => #[d]
        | none => #[]
      else
        match opts.warn.diag? "format-security" loc "format not a string literal and no format arguments" with
        | some d => #[d]
        | none => #[]
    | some sym =>
      match decodeUnits tu sym with
      | none => #[]
      | some units =>
        let vars : List TExpr := match fn.firstVar with
          | some i => args.drop i
          | none => []
        let st : St := { tags := tu.tags, opts := opts, loc := loc, fn := fn, vars := vars }
        if units.isEmpty then
          (st.warn "format-zero-length" s!"zero-length {fn.arch.name} format string").diags
        else
          let st := scan st (units.map Char.ofNat) 0
          if st.vars.isEmpty then st.diags
          else (st.warn "format-extra-args" "too many arguments for format").diags

/-- The name of the called function, unwrapping casts. -/
partial def calleeName (e : TExpr) : Option String :=
  match e.kind with
  | .var (.global name) => some name
  | .cast _ x => calleeName x
  | _ => none

/-! ## The TU walk -/

mutual
partial def walkStmt (tu : TUnit) (opts : LangOpts) (s : TStmt) (k : Array Diag) : Array Diag :=
  match s with
  | .expr e => walkExpr tu opts e k
  | .declLocal _ init => match init with | some i => walkInit tu opts i k | none => k
  | .compound items => items.foldl (fun k s => walkStmt tu opts s k) k
  | .if_ c t e => walkExpr tu opts c (walkStmt tu opts t (match e with | some x => walkStmt tu opts x k | none => k))
  | .while_ c b => walkExpr tu opts c (walkStmt tu opts b k)
  | .doWhile b c => walkExpr tu opts c (walkStmt tu opts b k)
  | .for_ init cond step body =>
    let k1 := match init with | some i => walkStmt tu opts i k | none => k
    let k2 := match cond with | some c => walkExpr tu opts c k1 | none => k1
    let k3 := match step with | some x => walkExpr tu opts x k2 | none => k2
    walkStmt tu opts body k3
  | .switch_ c body _ _ => walkExpr tu opts c (walkStmt tu opts body k)
  | .case_ _ b | .caseRange _ _ b => walkStmt tu opts b k
  | .default_ b => walkStmt tu opts b k
  | .label _ b => walkStmt tu opts b k
  | .return_ e => match e with | some x => walkExpr tu opts x k | none => k
  | _ => k

partial def walkExpr (tu : TUnit) (opts : LangOpts) (e : TExpr) (k : Array Diag) : Array Diag :=
  match e.kind with
  | .call f args =>
    let k := walkExpr tu opts f k
    let k := args.foldl (fun k e => walkExpr tu opts e k) k
    match calleeName f with
    | none => k
    | some name =>
      match fnOf tu name with
      | some fn => k ++ checkCall tu opts e.loc fn args
      | none => k
  | .unary _ x => walkExpr tu opts x k
  | .binary _ a b => walkExpr tu opts a (walkExpr tu opts b k)
  | .cmp _ a b => walkExpr tu opts a (walkExpr tu opts b k)
  | .logAnd a b => walkExpr tu opts a (walkExpr tu opts b k)
  | .logOr a b => walkExpr tu opts a (walkExpr tu opts b k)
  | .cond c t e2 => walkExpr tu opts c (walkExpr tu opts t (walkExpr tu opts e2 k))
  | .comma a b => walkExpr tu opts a (walkExpr tu opts b k)
  | .assign lhs rhs => walkExpr tu opts lhs (walkExpr tu opts rhs k)
  | .compoundAssign _ lhs rhs _ _ => walkExpr tu opts lhs (walkExpr tu opts rhs k)
  | .incDec _ _ x _ => walkExpr tu opts x k
  | .cast _ x => walkExpr tu opts x k
  | .addrOf x => walkExpr tu opts x k
  | .deref x => walkExpr tu opts x k
  | .member b _ _ => walkExpr tu opts b k
  | .vlaSizeof sz => walkExpr tu opts sz k
  | .vaArg ap => walkExpr tu opts ap k
  | .builtin _ args => args.foldl (fun k e => walkExpr tu opts e k) k
  | .stmtExpr body result =>
    let k := body.foldl (fun k s => walkStmt tu opts s k) k
    match result with | some r => walkExpr tu opts r k | none => k
  | .compoundLit _ init => walkInit tu opts init k
  | _ => k

partial def walkInit (tu : TUnit) (opts : LangOpts) (i : TInit) (k : Array Diag) : Array Diag :=
  match i with
  | .mk _ items => items.foldl (fun k it => match it with
      | .store _ e _ => walkExpr tu opts e k
      | _ => k) k

end

/-- The -Wformat pass: check every call site of a recognized format function. -/
def lintFormats (opts : LangOpts) (tu : TUnit) : Array Diag :=
  tu.funcs.foldl (fun k f => walkStmt tu opts f.body k) #[]

end C23.Sema

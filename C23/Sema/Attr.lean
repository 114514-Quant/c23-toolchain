/-
  C23.Sema.Attr — declaration attributes (phase 2, ELEC-500; docs/PHASE2.md §Attributes).
  Post-pass run by `Sema.Main.analyzeDiags` after a successful analysis: walks the AST of the
  translation unit, collects the C23 `[[...]]` and GNU `__attribute__((...))` attributes (the parser
  gives GNU ones `ns := some "gnu"`) of every declared function / object, and patches the typed TU:
  `TFunction` / `TGlobal` / `LocalVar` fields (`isWeak`, `sectionName`, `alignment`/`align`,
  `isUsed`, `maybeUnused`, `noreturn`, `noinline`, `alwaysInline`, `isConstructor`, `isDestructor`),
  `TUnit.weakRefs` (declared weak, not defined), `TUnit.formats`, `TUnit.aliases`. Unknown
  attributes produce `-Wattributes` warnings. Struct-layout attributes (`packed`, `aligned` on a
  record) are applied during Sema by `Sema.Decl.declareRecord` / `Sema.Layout.layoutRecord`
  (task PH2-GNU-PACKED); this pass only diagnoses them on enums.

  OWNER: task PH2-GNU-ATTR. CONTRACT STATUS: implemented (docs/PHASE2.md §9).
-/
import C23.Sema.Env
import C23.Sema.LintFlow

namespace C23.Sema
open C23.TAST

/-! ## Attribute arguments -/

/-- Decode the code units of an attribute string-literal argument (`section("name")`,
    `alias("target")`, `visibility("default")`). -/
private def attrString (units : Array Nat) : String :=
  String.mk (units.toList.map Char.ofNat)

/-- The single string-literal argument of an attribute, if there is exactly one. -/
private def argString? (a : AST.Attr) : Option String :=
  match a.args with
  | some args => match args.toList with
    | [t] => match t.kind with | .strLit _ units => some (attrString units) | _ => none
    | _ => none
  | none => none

/-- The single integer constant of an attribute argument (`aligned(N)`); general constant
    expressions are not re-evaluated here (a later task can lift `Sema.ConstEval`). -/
private def argInt? (a : AST.Attr) : Option Nat :=
  match a.args with
  | some args => match args.toList with
    | [t] => match t.kind with | .intLit v _ _ _ => some v | _ => none
    | _ => none
  | none => none

/-- Split an attribute argument clause on top-level commas (`format(printf, 1, 2)`). -/
private def splitArgs : List Token → Nat → Array Token → Array (Array Token) → Array (Array Token)
  | [], _, cur, acc => if cur.isEmpty then acc else acc.push cur
  | t :: rest, depth, cur, acc =>
    match t.kind with
    | .punct .lparen => splitArgs rest (depth + 1) (cur.push t) acc
    | .punct .rparen => splitArgs rest (depth - 1) (cur.push t) acc
    | .punct .comma => splitArgs rest depth #[] (acc.push cur)
    | _ => splitArgs rest depth (cur.push t) acc

/-- `format(archetype, string-pos, first-vararg-pos)`: the archetype and the two 1-based
    positions (GCC convention). -/
private def formatArgs? (a : AST.Attr) : Option (String × Nat × Nat) :=
  match splitArgs (a.args.getD #[]).toList 0 #[] #[] with
  | #[arch, fmt, first] =>
    match arch.toList, fmt.toList, first.toList with
    | [t1], [t2], [t3] =>
      match t1.kind, t2.kind, t3.kind with
      | .strLit _ u, .intLit m _ _ _, .intLit n _ _ _ => some (attrString u, m, n)
      | .ident s, .intLit m _ _ _, .intLit n _ _ _ => some (s, m, n)
      | _, _, _ => none
    | _, _, _ => none
  | _ => none

/-! ## Attribute kinds -/

/-- What an attribute means for the declared entity (docs/PHASE2.md §Attributes). -/
inductive AttrKind where
  /-- function does not return (`noreturn`, C23 `[[noreturn]]`) -/
  | noreturn
  /-- variable/parameter/function may be unused (`unused`, C23 `[[maybe_unused]]`) -/
  | maybeUnused
  /-- entity must be kept even if unreferenced (`used`) -/
  | used
  /-- minimum alignment in bytes (`aligned(N)`) -/
  | aligned
  /-- named section (`section("s")`) -/
  | secName
  /-- weak binding (`weak`) -/
  | weak
  /-- alias of another symbol (`alias("t")`) -/
  | alias
  /-- printf-style format checking (`format(arch, fmt, first)`) -/
  | format
  /-- run before/after `main` (`constructor` / `destructor`) -/
  | ctor | dtor
  /-- never inline (`noinline`) / always inline (`always_inline`) -/
  | noinline | alwaysInline
  /-- recognized, no code effect in this implementation (`const`, `pure`, `malloc`, ...) -/
  | accept
  /-- `deprecated` / `[[deprecated]]` (with optional message): -Wdeprecated-declarations -/
  | deprecated
  /-- `warn_unused_result` / `[[nodiscard]]` (with optional message): -Wunused-result -/
  | nodiscard
  /-- `nonnull` / `nonnull(i, …)`: -Wnonnull -/
  | nonnull
  /-- GNU `cleanup(f)` on a block-scope automatic object: expanded by the cleanup pass below -/
  | cleanup
  /-- unknown attribute of a known namespace: `-Wattributes` -/
  | unknown
  /-- unknown namespace prefix: ignored per C23 6.7.13.4 -/
  | otherNs

private def c23Kind (name : String) : AttrKind :=
  match name with
  | "noreturn" => .noreturn
  | "maybe_unused" => .maybeUnused
  | "deprecated" => .deprecated
  | "nodiscard" => .nodiscard
  | "fallthrough" | "unsequenced" | "reproducible" => .accept
  | _ => .unknown

private def gnuKind (name : String) : AttrKind :=
  match name with
  | "noreturn" => .noreturn
  | "unused" => .maybeUnused
  | "used" => .used
   | "aligned" => .aligned
   | "section" => .secName
   | "weak" => .weak
   | "alias" => .alias
   | "format" => .format
  | "constructor" => .ctor
  | "destructor" => .dtor
  | "noinline" => .noinline
  | "always_inline" => .alwaysInline
  -- recognized, no code effect in this implementation
  | "const" | "pure" | "malloc" | "returns_nonnull"
  | "cold" | "hot" | "leaf" | "nothrow" | "fallthrough" | "visibility"
  | "packed" | "may_alias" | "transparent_union" | "sentinel" | "cdecl" | "stdcall"
  | "fastcall" | "thiscall" | "no_instrument_function" | "no_split_stack" | "noclone"
  | "no_icf" | "no_profile_instrument_function" | "no_sanitize" | "no_sanitize_address"
  | "no_sanitize_thread" | "no_sanitize_undefined" | "no_stack_limit" | "no_stack_protector"
  | "no_reorder" | "externally_visible" | "retain" | "weakref" | "copy" | "dllexport"
  | "dllimport" | "interrupt" | "naked" | "noescape" | "tainted_args" | "access"
  | "assume_aligned" | "alloc_size" | "alloc_align" | "artificial" | "flatten" | "target"
  | "target_clones" | "optimize" | "optimize_for_size" | "indirect_branch" | "function_return"
  | "zero_call_used_regs" | "no_caller_save_registers" | "interrupt_handler"
  | "sp_switch" | "exception_handler" | "ms_abi" | "sysv_abi" | "callee_pop_aggregate_return"
  | "patchable_function_entry" => .accept
  | "deprecated" => .deprecated
  | "warn_unused_result" => .nodiscard
  | "nonnull" => .nonnull
  | "cleanup" => .cleanup
  | _ => .unknown

private def kindOf (a : AST.Attr) : AttrKind :=
  match a.ns with
  | some "gnu" => gnuKind a.name
  | none => c23Kind a.name
  | _ => .otherNs

/-! ## Effects of one entity's attributes -/

/-- Code effects of the attributes of one declared entity. -/
private structure Fx where
  noreturn : Bool := false
  weak : Bool := false
  used : Bool := false
  maybeUnused : Bool := false
  noinline : Bool := false
  alwaysInline : Bool := false
  ctor : Bool := false
  dtor : Bool := false
  /-- `constructor(N)` / `destructor(N)` priority (GCC: 0–65535). -/
  ctorPrio : Option Nat := none
  dtorPrio : Option Nat := none
  align : Option Nat := none
  secName : Option String := none
  alias : Option String := none
  format : Option (String × Nat × Nat) := none

/-- The priority argument of `constructor(N)` / `destructor(N)` (task PH3-CTORPRIO): an
    integer constant expression in 0–65535 (GCC's `MAX_INIT_PRIORITY`); 0–100 is reserved
    for the implementation and warns (GCC `-Wprio-ctor-dtor`, on by default).  We accept a
    single integer literal token, optionally negated — general constant expressions are not
    re-evaluated here (see `argInt?`).  A non-constant or out-of-range argument is an error
    and the attribute is dropped (GCC drops it too).  `none` (no argument) = bare
    `constructor` / `destructor`: no priority. -/
private def prioArg? (a : AST.Attr) (what : String) : SemaM (Option Nat) := do
  match a.args with
  | none => pure none
  | some args =>
    match args.toList with
    | [] => pure none  -- `constructor()`: treated like the bare attribute
    | _ =>
      let intOf (t : Token) : Option Int :=
        match t.kind with | .intLit v _ _ _ => some v | _ => none
      let val? : Option Int :=
        match args.toList with
        | [t] => intOf t
        | [t1, t2] => match t1.kind, intOf t2 with
          | .punct .minus, some v => some (-v)
          | _, _ => none
        | _ => none
      match val? with
      | none =>
        recordError { loc := a.loc, msg := s!"{what} priorities must be integers" }
        pure none
      | some v =>
        if v < 0 || v > 65535 then
          recordError { loc := a.loc, msg := s!"{what} priorities must be integers from 0 to 65535" }
          pure none
        else
          if v <= 100 then
            warn a.loc s!"{what} priorities from 0 to 100 are reserved for the implementation"
          pure (some v.toNat)

/-- Interpret the attributes of one entity: fold the effects, warn about unknown ones. -/
private def foldAttrs (attrs : List AST.Attr) : SemaM Fx := do
  let mut fx : Fx := {}
  for a in attrs do
    match kindOf a with
    | .otherNs => pure ()
    | .unknown => warnFlag "attributes" a.loc s!"'{a.name}' attribute directive ignored"
    | .accept => pure ()
    | .noreturn => fx := { fx with noreturn := true }
    | .maybeUnused => fx := { fx with maybeUnused := true }
    | .used => fx := { fx with used := true }
    | .weak => fx := { fx with weak := true }
    | .noinline => fx := { fx with noinline := true }
    | .alwaysInline => fx := { fx with alwaysInline := true }
    | .dtor => fx := { fx with dtor := true, dtorPrio := fx.dtorPrio <|> (← prioArg? a "destructor") }
    | .ctor => fx := { fx with ctor := true, ctorPrio := fx.ctorPrio <|> (← prioArg? a "constructor") }
    | .aligned =>
      match argInt? a with
      | some n => fx := { fx with align := some (max n (fx.align.getD 0)) }
      | none => pure ()  -- bare `aligned`: no effect here
    | .secName =>
      match argString? a with
      | some s => fx := { fx with secName := some s }
      | none => pure ()  -- malformed: ignored
    | .alias =>
      match argString? a with
      | some s => fx := { fx with alias := some s }
      | none => pure ()
    | .format =>
      match formatArgs? a with
      | some f => fx := { fx with format := some f }
      | none => pure ()
    | .deprecated => pure ()  -- decoded by `attrWarnOf` below
    | .nodiscard => pure ()
    | .nonnull => pure ()
    | .cleanup => pure ()  -- expanded by the cleanup pass below
  return fx


/-! ## Collecting the attributes of declared entities -/

/-- One declared entity: a function or an object, with all its attributes. -/
private structure Ent where
  /-- declared name -/
  name : String
  /-- it is a function (the declarator's first derivation is a parameter list) -/
  isFunc : Bool
  /-- all attributes: leading, declaration-specifier and declarator-trailing -/
  attrs : List AST.Attr
  /-- source location of the declarator (matches `LocalVar.loc` / `TGlobal.loc`) -/
  loc : SrcLoc := {}

/-- The attributes of the declaration specifiers that appertain to the declared entity. -/
private def specAttrs (specs : List AST.DeclSpec) : List AST.Attr :=
  specs.flatMap fun s => match s with | .attrs as => as | _ => []

/-- Does `specs` declare a typedef? (typedefs have no entity to patch) -/
private def isTypedef (specs : List AST.DeclSpec) : Bool :=
  specs.any fun s => match s with | .storage .typedef => true | _ => false

/-- The entity declared by one declarator, if it names one. -/
private def entOf (attrs : List AST.Attr) (d : AST.Declarator) : Option Ent :=
  match d.name with
  | some name =>
    let isFunc := match d.derived with
      | .func _ _ _ :: _ => true
      | .funcOld _ _ :: _ => true
      | _ => false
    some { name := name, isFunc := isFunc, attrs := attrs ++ d.attrs, loc := d.loc }
  | none => none

/-- The entities declared by one (block- or file-scope) declaration. -/
private def entsOfDecl (d : AST.Decl) : List Ent :=
  match d with
  | .normal attrs specs inits _ =>
    if isTypedef specs then []  -- typedefs: no entity to patch
    else inits.filterMap fun i => entOf (attrs ++ specAttrs specs) i.decl
  | _ => []

/-! ## Attributes on struct/union/enum specifiers -/

/-- Diagnose the attributes of one struct/union/enum specifier or member: unknown attributes
    are reported as unknown; `packed`/`aligned` on a *record* are implemented by
    `Sema.Decl.declareRecord`/`Sema.Layout.layoutRecord` and accepted silently, while on an
    *enum* they have no layout to change and are reported as not supported. -/
private def tagDiags (attrs : List AST.Attr) (isEnum : Bool := false) : SemaM Unit :=
  for a in attrs do
    match kindOf a with
    | .unknown => warnFlag "attributes" a.loc s!"'{a.name}' attribute directive ignored"
    | .otherNs => pure ()
    | _ =>
      if a.name == "packed" || a.name == "aligned" then
        if isEnum then
          warnFlag "attributes" a.loc s!"'{a.name}' attribute on enum types is not supported yet"
        else
          pure ()  -- record layout attribute, applied by Sema.Decl
      else
        pure ()  -- accepted, no effect

/-- Diagnose the attributes of the declaration specifiers: struct/union/enum specifiers and
    their members/enumerators (see `tagDiags`). -/
private partial def specTagDiags (specs : List AST.DeclSpec) : SemaM Unit :=
  for s in specs do
    match s with
    | .typeSpec t =>
      match t with
      | .record _ attrs _ members _ =>
        tagDiags attrs
        for m in (members.getD []) do
          match m with
          | .field mas mspecs _ _ =>
            tagDiags (mas ++ specAttrs mspecs)
            specTagDiags mspecs
          | _ => pure ()
      | .enum attrs _ _ enums _ =>
        tagDiags attrs (isEnum := true)
        for e in (enums.getD []) do
          tagDiags e.attrs (isEnum := true)
      | _ => pure ()
    | _ => pure ()

/-! ## Applying the attributes to the typed unit -/

/-- Patch the `TFunction`s named `name`. -/
private def patchFuncs (fs : List TFunction) (name : String) (fx : Fx) : List TFunction :=
  fs.map fun f =>
    if f.name == name then
      { f with noreturn := f.noreturn || fx.noreturn
               isWeak := f.isWeak || fx.weak
               isUsed := f.isUsed || fx.used
               maybeUnused := f.maybeUnused || fx.maybeUnused
               noinline := f.noinline || fx.noinline
               alwaysInline := f.alwaysInline || fx.alwaysInline
               isConstructor := f.isConstructor || fx.ctor
               isDestructor := f.isDestructor || fx.dtor
               ctorPriority := f.ctorPriority <|> fx.ctorPrio
               dtorPriority := f.dtorPriority <|> fx.dtorPrio
               sectionName := f.sectionName <|> fx.secName
               alignment := max f.alignment (fx.align.getD 0) }
    else f

/-- Patch the `TGlobal`s selected by `p`. -/
private def patchGlobals (gs : List TGlobal) (p : TGlobal → Bool) (fx : Fx) :
    List TGlobal :=
  gs.map fun g =>
    if p g then
      { g with isWeak := g.isWeak || fx.weak
               isUsed := g.isUsed || fx.used
               maybeUnused := g.maybeUnused || fx.maybeUnused
               align := max g.align (fx.align.getD 0)
               sectionName := g.sectionName <|> fx.secName }
    else g

/-- Patch the locals of the `TFunction`s named `name`. -/
private def patchAttrs (fs : List TFunction) (fname : String) (lname : String)
    (loc : SrcLoc) (fx : Fx) : List TFunction :=
  fs.map fun f =>
    if f.name == fname then
      { f with locals := f.locals.map fun l =>
        if l.name == lname && l.loc == loc then
          { l with maybeUnused := l.maybeUnused || fx.maybeUnused
                   align := max l.align (fx.align.getD 0) }
        else l }
    else f

/-- Apply the attributes of one entity to the typed unit.  `fn` is the enclosing function
    for block-scope declarations (`none` at file scope). -/
private def applyEnt (tu : TUnit) (e : Ent) (fn : Option String) : SemaM TUnit := do
  let fx ← foldAttrs e.attrs
  let mut tu := tu
  match fn with
  | none =>
    -- file-scope entity: patch the definition (if any), record weak refs / aliases / formats
    let isFn := tu.funcs.any (·.name == e.name)
    let isObj := tu.globals.any (·.name == e.name)
    if isFn then tu := { tu with funcs := patchFuncs tu.funcs e.name fx }
    if isObj then tu := { tu with globals := patchGlobals tu.globals (·.name == e.name) fx }
    if fx.weak && !isFn && !isObj then
      tu := { tu with weakRefs := tu.weakRefs.insert e.name }
    if let some t := fx.alias then
      tu := { tu with aliases := tu.aliases.insert (e.name, t) }
    if let some (arch, m, n) := fx.format then
      tu := { tu with formats := tu.formats.insert ⟨e.name, arch, m, n⟩ }
  | some enclosing =>
    -- block-scope entity: a local, a block-scope static (a mangled global) or a declared function
    let isBlockStatic (g : TGlobal) : Bool :=
      g.loc == e.loc && (g.name == e.name || g.name.startsWith (e.name ++ "."))
    match tu.funcs.findIdx? (·.name == enclosing) with
    | some i =>
      let fd := tu.funcs[i]!
      if fd.locals.any (fun l => l.name == e.name && l.loc == e.loc) then
        -- automatic object or parameter
        tu := { tu with funcs := patchAttrs tu.funcs enclosing e.name e.loc fx }
      else if tu.globals.any isBlockStatic then
        -- block-scope static: patch the mangled global
        tu := { tu with globals := patchGlobals tu.globals isBlockStatic fx }
      else if (tu.globals.any (·.name == e.name)) then
        tu := { tu with globals := patchGlobals tu.globals (·.name == e.name) fx }
      else if fx.weak then
        tu := { tu with weakRefs := tu.weakRefs.insert e.name }
    | none => pure ()  -- no definition of the enclosing function: nothing to patch
  return tu


mutual
/-- The block items whose declarations we collect (of one compound item list). -/
private partial def itemEnts (it : AST.BlockItem) : List Ent :=
  match it with
  | .decl d =>
    entsOfDecl d ++
      (match d with
       | .normal _ _ inits _ =>
         inits.flatMap fun i => i.init.map initEnts |>.getD []
       | _ => [])
  | .stmt s => stmtEnts s
  | _ => []

/-- The entities declared inside an initializer (statement expressions may
    contain declarations). -/
private partial def initEnts (i : AST.Initializer) : List Ent :=
  match i with
  | .expr e => exprEnts e
  | .list items _ => items.flatMap fun p => initEnts p.2

/-- The entities declared inside one expression: statement expressions are the
    only expressions that can contain declarations. -/
private partial def exprEnts (e : AST.Expr) : List Ent :=
  match e with
  | .ident _ _ | .intLit .. | .floatLit .. | .charLit .. | .strLit .. | .boolLit _ _
  | .nullptr _ | .sizeofType _ _ | .alignofType _ _ | .typesCompatible _ _ _
  | .offsetOf _ _ _ => []
  | .generic _ assocs _ => assocs.flatMap fun p => exprEnts p.2
  | .unary _ a _ => exprEnts a
  | .binary _ a b _ => exprEnts a ++ exprEnts b
  | .assign _ a b _ => exprEnts a ++ exprEnts b
  | .cond c t el _ => exprEnts c ++ exprEnts t ++ exprEnts el
  | .comma a b _ => exprEnts a ++ exprEnts b
  | .cast _ a _ => exprEnts a
  | .sizeofExpr a _ => exprEnts a
  | .alignofExpr a _ => exprEnts a
  | .call f args _ => exprEnts f ++ args.flatMap exprEnts
  | .index a i _ => exprEnts a ++ exprEnts i
  | .member a _ _ _ => exprEnts a
  | .compoundLit _ _ init _ => initEnts init
  | .vaArg a _ _ => exprEnts a
  | .chooseExpr c a b _ => exprEnts c ++ exprEnts a ++ exprEnts b
  | .stmtExpr items _ => items.flatMap itemEnts

/-- The entities declared inside a statement, in source order. -/
private partial def stmtEnts (s : AST.Stmt) : List Ent :=
  match s with
  | .compound items _ => items.flatMap itemEnts
  | .labeled _ _ s _ => stmtEnts s
  | .case_ _ s _ | .caseRange _ _ s _ => stmtEnts s
  | .default_ s _ => stmtEnts s
  | .if_ _ _ t e _ => stmtEnts t ++ (e.map stmtEnts).getD []
  | .switch_ _ _ b _ => stmtEnts b
  | .while_ _ _ b _ => stmtEnts b
  | .doWhile _ b _ _ => stmtEnts b
  | .expr _ e _ => (e.map exprEnts).getD []
  | .for_ _ init _ _ b _ =>
    (match init with
     | .decl d => entsOfDecl d
     | .expr e => exprEnts e
     | .none => []) ++ stmtEnts b
  | _ => []
end

/-- The block-scope entities of one function definition: `(enclosing function, entity)`. -/
private def bodyEnts (d : AST.Declarator)
    (krDecls : List AST.Decl) (body : AST.Stmt) : List (String × Ent) :=
  match d.name with
  | none => []
  | some fname =>
    let paramEnts :=
      match d.derived with
      | .func ps _ _ :: _ => ps.flatMap fun pd =>
          (entOf (pd.attrs ++ specAttrs pd.specs) pd.decl).toList.map (fname, ·)
      | _ => []
    let krEnts := krDecls.flatMap fun kd => (entsOfDecl kd).map (fname, ·)
    let localEnts := stmtEnts body |>.map (fname, ·)
    paramEnts ++ krEnts ++ localEnts

/-- Walk one declaration: tag-attribute diagnostics, then the entities' attributes. -/
private def walkDecl (tu : TUnit) (d : AST.Decl) (fn : Option String) : SemaM TUnit := do
  match d with
  | .normal _ specs _ _ => specTagDiags specs
  | _ => pure ()
  let mut tu := tu
  for e in entsOfDecl d do
    tu ← applyEnt tu e fn
  return tu

/-- Walk one function definition: the function itself (file scope), then its parameters and
    the block-scope declarations of its body. -/
private def walkFuncDef (tu : TUnit) (attrs : List AST.Attr) (specs : List AST.DeclSpec)
    (d : AST.Declarator) (krDecls : List AST.Decl) (body : AST.Stmt) : SemaM TUnit := do
  specTagDiags specs
  let mut tu := tu
  -- the function itself (file-scope entity)
  if let some e := entOf (attrs ++ specAttrs specs) d then
    tu ← applyEnt tu e none
  -- parameters and locals
  for (fname, e) in bodyEnts d krDecls body do
    tu ← applyEnt tu e (some fname)
  return tu

/-- Walk one external declaration (file scope). -/
private def walkExternal (tu : TUnit) (ed : AST.ExternalDecl) : SemaM TUnit := do
  match ed with
  | .funcDef attrs specs d body _ => walkFuncDef tu attrs specs d [] body
  | .funcDefKR attrs specs d krDecls body _ => walkFuncDef tu attrs specs d krDecls body
  | .decl d => walkDecl tu d none
  | .asm _ _ => return tu

/-! ## Attribute warnings (task PH3-L1-WARN)

    -Wdeprecated-declarations: a reference to a `deprecated` entity inside a function body
    (a declaration alone does not warn).
    -Wunused-result: a `warn_unused_result` / `[[nodiscard]]` function whose result is
    discarded at statement level (an explicit `(void)` cast does not warn).
    -Wnonnull: a call of a `nonnull` function with a compile-time null pointer argument. -/

/-- The warning-relevant attributes of one declared entity. -/
private structure AttrWarn where
  name : String
  loc : SrcLoc
  /-- `deprecated` / `[[deprecated]]`: the optional message (`""` = bare). -/
  deprecated : Option String := none
  /-- `nodiscard` / `warn_unused_result`: the optional message (`""` = bare). -/
  nodiscard : Option String := none
  /-- which attribute was seen for `nodiscard` (for the GCC wording) -/
  nodiscardAttr : String := ""
  /-- `nonnull` argument indices (1-based); `some []` = bare `nonnull` (all pointer args). -/
  nonnull : Option (List Nat) := none

private def nonnullArgsOf (a : AST.Attr) : List Nat :=
  (splitArgs (a.args.getD #[]).toList 0 #[] #[]).toList.map fun ts =>
    match ts.toList with
    | [t] => match t.kind with | .intLit v _ _ _ => v | _ => 0
    | _ => 0

/-- The 1-based argument indices of `nonnull(i, j, …)`; `none` for a bare `nonnull`. -/
private def nonnullArgs? (a : AST.Attr) : Option (List Nat) :=
  match a.args with
  | none => none
  | some _ => some (nonnullArgsOf a)

/-- The warning-relevant attributes of one entity.  The standard `[[...]]` spellings
    (namespace `none`) are inert before C23, where the attribute syntax itself is a
    constraint violation the parser already diagnoses; only the GNU `__attribute__`
    spellings take effect there. -/
private def attrWarnOf (preC23 : Bool) (e : Ent) : AttrWarn :=
  e.attrs.foldl (fun w a =>
    match a.ns with
    | none =>
        if preC23 then w
        else if a.name == "deprecated" then { w with deprecated := some ((argString? a).getD "") }
        else if a.name == "nodiscard" then
          { w with nodiscard := some ((argString? a).getD ""), nodiscardAttr := "nodiscard" }
        else w
    | some "gnu" =>
        if a.name == "deprecated" then { w with deprecated := some ((argString? a).getD "") }
        else if a.name == "warn_unused_result" then
          { w with nodiscard := some ((argString? a).getD ""), nodiscardAttr := "warn_unused_result" }
        else if a.name == "nonnull" then { w with nonnull := some (nonnullArgsOf a) }
        else w
    | _ => w)
    { name := e.name, loc := e.loc }

/-- All entities of the TU (file scope and block scope), in declaration order. -/
private def allEnts (ast : AST.TranslationUnit) : List Ent :=
  ast.decls.flatMap fun ed =>
    match ed with
    | .funcDef attrs specs d body _ =>
        (entOf (attrs ++ specAttrs specs) d).toList ++ (bodyEnts d [] body).map (·.2)
    | .funcDefKR attrs specs d krDecls body _ =>
        (entOf (attrs ++ specAttrs specs) d).toList ++ (bodyEnts d krDecls body).map (·.2)
    | .decl d => entsOfDecl d
    | .asm _ _ => []

/-- Is `e` a compile-time null pointer constant (`0`, `(void*)0`, `nullptr`, `NULL`)? -/
private partial def attrNullConst : TExpr → Bool
  | .mk (.intConst v) _ _ => v == 0
  | .mk (.cast k inner) _ _ =>
      (k == .nullToPtr || k == .noop || k == .lvalueToRvalue) && attrNullConst inner
  | _ => false

private def warnEnt? (tbl : List AttrWarn) (name : String) : Option AttrWarn :=
  tbl.find? (·.name == name)

/-- One attribute-warning finding inside a function body. -/
private inductive AttrFinding where
  | deprecatedRef (loc : SrcLoc) (name : String)
  | unusedResult (loc : SrcLoc) (name : String)
  | nonnullArg (loc : SrcLoc) (name : String) (arg : Nat)

/-- The `nonnull` findings of one call's arguments. -/
private def nonnullFindings (w : AttrWarn) (args : List TExpr) : Array AttrFinding :=
  let idxs := match w.nonnull with
    | none => []
    | some [] => (List.range args.length).map (· + 1)
    | some is => is
  idxs.foldl (fun acc i =>
    match args[i - 1]? with
    | some a =>
        let isPtr := match a.ty.ty with | .pointer _ | .nullptrT => true | _ => false
        if isPtr && attrNullConst a then acc.push (.nonnullArg a.loc w.name i) else acc
    | none => acc) #[]

/-- Is `e` a statement-level discarded call of a `nodiscard` function? (A trailing
    element of a comma expression counts; an explicit `(void)` cast does not.) -/
private partial def discardedCall? (tbl : List AttrWarn) : TExpr → Option (String × SrcLoc)
  | e =>
    match e.kind with
    | .call f _ =>
        match (lintStripConv f).kind with
        | .var (.global name) =>
            match warnEnt? tbl name with
            | some w => if w.nodiscard.isSome then some (name, e.loc) else none
            | none => none
        | _ => none
    | .comma _ b => discardedCall? tbl b
    | _ => none

/-! ## GNU `cleanup(f)` expansion (task PH3-L2-CLEANUP)

    `__attribute__((cleanup(f)))` on a block-scope automatic object: `f(&obj)` is called
    when the object leaves scope — at the end of its block, at `break` / `continue` /
    `return` and at a `goto` that leaves the declaration's scope, and at the end of each
    loop iteration. Several objects of one scope are cleaned in reverse declaration
    order. The pass rewrites the typed statement tree of every function that declares
    such an object, inserting explicit calls before each exit point (a `return` stores
    its value in a hidden temporary first). Functions without `cleanup` declarations are
    left untouched. -/

/-- One block-scope automatic object with `cleanup(f)`, after resolution. -/
private structure CleanupVar where
  /-- local id of the cleaned object -/
  id : Nat
  /-- name of the cleanup function -/
  fname : String
  /-- its function type -/
  fty : QType
  /-- type of the cleaned object -/
  ty : QType
  /-- the single prototyped parameter of the cleanup function, if any -/
  param : Option QType
  /-- declaration location (the call's source location) -/
  loc : SrcLoc

/-- The single identifier argument of a `cleanup` attribute, if well-formed. -/
private def cleanupArg? (a : AST.Attr) : Option String :=
  match a.args with
  | some ts =>
      match ts.toList with
      | [t] => match t.kind with | .ident n => some n | _ => none
      | _ => none
  | none => none

/-- The `gnu` `cleanup` attribute of an attribute list, if present. -/
private def cleanupAttrOf (attrs : List AST.Attr) : Option AST.Attr :=
  attrs.find? fun a => a.ns == some "gnu" && a.name == "cleanup"

/-- Is `&v` (pointer to `vt`) acceptable as a parameter of type `pt`? -/
private def clPtrCompat (pt vt : QType) : Bool :=
  match pt.ty with
  | .pointer el =>
      (match el.ty with | .void => true | _ => false) ||
      (el.unqual == vt.unqual && (!vt.quals.const || el.quals.const) &&
        (!vt.quals.volatile || el.quals.volatile))
  | _ => false

/-- Resolve the `cleanup` requirements of one function: for every block-scope automatic
    object with the attribute, its local id and the cleanup function's type. -/
private def clCollect (tu : TUnit) (fd : TFunction) (ents : List Ent) :
    SemaM (List (Nat × CleanupVar)) := do
  let mut out : List (Nat × CleanupVar) := []
  for e in ents do
    match cleanupAttrOf e.attrs with
    | none => pure ()
    | some a =>
      match cleanupArg? a with
      | none => semaFail e.loc "cleanup argument not a function"
      | some name =>
        match tu.funcs.find? (fun f => f.name == name) with
        | none =>
            -- an object (global or local) is not a function; anything else is undeclared
            if tu.globals.any (fun g => g.name == name) ||
                fd.locals.any (fun l => l.name == name) then
              semaFail e.loc "cleanup argument not a function"
            else
              semaFail e.loc s!"use of undeclared identifier '{name}'"
        | some f =>
          match fd.locals.findIdx? (fun l => l.name == e.name && l.loc == e.loc) with
          | none => warnFlag "attributes" e.loc "'cleanup' attribute ignored"
          | some i =>
            let lv := fd.locals[i]!
            if lv.isParam then
              warnFlag "attributes" e.loc "'cleanup' attribute ignored"
            else
              let param := match f.ty.ty with
                | .func _ ps _ proto => if proto && ps.length == 1 then ps.head? else none
                | _ => none
              match param with
              | some p =>
                unless clPtrCompat p lv.ty do
                  warnFlag "incompatible-pointer-types" e.loc
                    s!"passing argument 1 of '{name}' from incompatible pointer type"
              | _ => pure ()
              out := (i, { id := i, fname := name, fty := f.ty, ty := lv.ty,
                           param := param, loc := e.loc }) :: out
  pure out.reverse

/-- The call `f(&obj)` for one cleaned object, as an expression statement. -/
private def clCall (cv : CleanupVar) : TStmt :=
  let loc := cv.loc
  let callee := mkCast .funcDecay (mkExpr (.var (.global cv.fname)) cv.fty loc)
      (CType.pointer cv.fty).q
  let arg := mkExpr (.addrOf (mkExpr (.var (.local cv.id)) cv.ty loc)) (CType.pointer cv.ty).q loc
  let arg := match cv.param with
    | some p =>
        if arg.ty == p.unqual then arg
        else match p.ty with | .pointer _ => mkCast .ptrToPtr arg p.unqual | _ => arg
    | none => arg
  let ret := match cv.fty.ty with | .func r _ _ _ => r.unqual | _ => CType.void.q
  .expr (mkExpr (.call callee [arg]) ret loc)

/-- The cleanup calls of one scope's objects, in reverse declaration order. -/
private def clCalls (vars : List (Nat × CleanupVar)) (ids : Array Nat) : List TStmt :=
  ids.reverse.toList.filterMap fun id =>
    match (vars.find? fun p => p.1 == id) with
    | some (_, cv) => some (clCall cv)
    | none => none

private structure ClScope where
  sid : Nat
  ids : Array Nat := #[]

private structure ClJump where
  kBreak : Option Nat := none
  kCont : Option Nat := none

private structure ClEnv where
  vars : List (Nat × CleanupVar) := []
  scopes : List ClScope := []
  jumps : List ClJump := []
  nid : Nat := 0
  nextTmp : Nat := 0
  tmps : List (QType × Nat) := []
  labels : List (String × List Nat) := []

/-- Push a fresh scope. -/
private def clPush (env : ClEnv) : ClEnv :=
  { env with scopes := { sid := env.nid } :: env.scopes, nid := env.nid + 1 }

/-- Record a cleaned object in the innermost scope. -/
private def clRecord (env : ClEnv) (id : Nat) : ClEnv :=
  match env.scopes with
  | sc :: rest => { env with scopes := { sc with ids := sc.ids.push id } :: rest }
  | [] => env

/-- Pop the innermost scope: its cleanup calls (reverse declaration order). -/
private def clPop (env : ClEnv) : List TStmt × ClEnv :=
  (clCalls env.vars (match env.scopes with | sc :: _ => sc.ids | [] => #[]),
   { env with scopes := env.scopes.tail })

/-- Cleanup calls of every scope from stack index `k` up (innermost first). -/
private def clCleansFrom (env : ClEnv) (k : Nat) : List TStmt :=
  List.flatten ((env.scopes.take (env.scopes.length - k)).map fun sc => clCalls env.vars sc.ids)

/-- A hidden return temporary of type `ty` (one per type and function). -/
private def clTmp (env : ClEnv) (ty : QType) : Nat × ClEnv :=
  match env.tmps.find? (fun p => p.1 == ty) with
  | some (_, id) => (id, env)
  | none => (env.nextTmp, { env with tmps := (ty, env.nextTmp) :: env.tmps, nextTmp := env.nextTmp + 1 })


mutual
private partial def clExpr (env : ClEnv) (e : TExpr) : TExpr × ClEnv :=
  let mk (k : TExprKind) : TExpr := mkExpr k e.ty e.loc
  match e.kind with
  | .intConst _ | .floatConst _ | .decConst _ _ | .strLit _ | .var _ => (e, env)
  | .unary op a => let (a, env) := clExpr env a; (mk (.unary op a), env)
  | .binary op a b =>
      let (a, env) := clExpr env a; let (b, env) := clExpr env b
      (mk (.binary op a b), env)
  | .cmp op a b => let (a, env) := clExpr env a; let (b, env) := clExpr env b
      (mk (.cmp op a b), env)
  | .ptrAdd p i neg es ves =>
      let (p, env) := clExpr env p; let (i, env) := clExpr env i
      let (ves, env) := clExprOpt env ves
      (mk (.ptrAdd p i neg es ves), env)
  | .ptrDiff a b es ves =>
      let (a, env) := clExpr env a; let (b, env) := clExpr env b
      (mk (.ptrDiff a b es ves), env)
  | .logAnd a b => let (a, env) := clExpr env a; let (b, env) := clExpr env b
      (mk (.logAnd a b), env)
  | .logOr a b => let (a, env) := clExpr env a; let (b, env) := clExpr env b
      (mk (.logOr a b), env)
  | .cond c t el =>
      let (c, env) := clExpr env c; let (t, env) := clExpr env t; let (el, env) := clExpr env el
      (mk (.cond c t el), env)
  | .comma a b => let (a, env) := clExpr env a; let (b, env) := clExpr env b
      (mk (.comma a b), env)
  | .assign l r => let (l, env) := clExpr env l; let (r, env) := clExpr env r
      (mk (.assign l r), env)
  | .compoundAssign op l r ct pes =>
      let (l, env) := clExpr env l; let (r, env) := clExpr env r
      (mk (.compoundAssign op l r ct pes), env)
  | .incDec pre inc a d => let (a, env) := clExpr env a; (mk (.incDec pre inc a d), env)
  | .cast k a => let (a, env) := clExpr env a; (mk (.cast k a), env)
  | .addrOf a => let (a, env) := clExpr env a; (mk (.addrOf a), env)
  | .deref a => let (a, env) := clExpr env a; (mk (.deref a), env)
  | .member b off bf => let (b, env) := clExpr env b; (mk (.member b off bf), env)
  | .call f args =>
      let (f, env) := clExpr env f; let (args, env) := clExprList env args
      (mk (.call f args), env)
  | .compoundLit obj init => let (init, env) := clInit env init
      (mk (.compoundLit obj init), env)
  | .vlaSizeof sz => let (sz, env) := clExpr env sz; (mk (.vlaSizeof sz), env)
  | .vaArg ap => let (ap, env) := clExpr env ap; (mk (.vaArg ap), env)
  | .builtin b args => let (args, env) := clExprList env args; (mk (.builtin b args), env)
  | .stmtExpr body res =>
      let env := clPush env
      let (body, env) := clStmts env body
      let (cleans, env) := clPop env
      let (res, env) := clExprOpt env res
      (mk (.stmtExpr (body ++ cleans) res), env)

private partial def clExprOpt (env : ClEnv) : Option TExpr → Option TExpr × ClEnv
  | none => (none, env)
  | some e => let (e, env) := clExpr env e; (some e, env)

private partial def clExprList (env : ClEnv) : List TExpr → List TExpr × ClEnv
  | [] => ([], env)
  | e :: rest =>
      let (e1, env1) := clExpr env e
      let (r1, env2) := clExprList env1 rest
      (e1 :: r1, env2)

private partial def clInit (env : ClEnv) (i : TInit) : TInit × ClEnv :=
  match i with
  | .mk zf items =>
      let (items1, env1) := clInitItems env items
      (TInit.mk zf items1, env1)

private partial def clInitItems (env : ClEnv) : List InitItem → List InitItem × ClEnv
  | [] => ([], env)
  | it :: rest =>
      match it with
      | .store off e bf =>
          let (e, env) := clExpr env e
          let (rest1, env) := clInitItems env rest
          (.store off e bf :: rest1, env)
      | .string .. =>
          let (rest1, env) := clInitItems env rest
          (it :: rest1, env)

private partial def clInitOpt (env : ClEnv) : Option TInit → Option TInit × ClEnv
  | none => (none, env)
  | some i => let (i1, env1) := clInit env i; (some i1, env1)

private partial def clStmtOpt (env : ClEnv) : Option TStmt → Option TStmt × ClEnv
  | none => (none, env)
  | some s => let (s1, env1) := clStmt env s; (some s1, env1)

private partial def clStmts (env : ClEnv) : List TStmt → List TStmt × ClEnv
  | [] => ([], env)
  | s :: rest =>
      let (s1, env1) := clStmt env s
      let (r1, env2) := clStmts env1 rest
      (s1 :: r1, env2)

private partial def clStmt (env : ClEnv) (s : TStmt) : TStmt × ClEnv :=
  match s with
  | .expr e => let (e, env) := clExpr env e; (.expr e, env)
  | .declLocal id init =>
      let env := match (env.vars.find? fun p => p.1 == id) with
        | some _ => clRecord env id
        | none => env
      let (init, env) := clInitOpt env init
      (.declLocal id init, env)
  | .compound items =>
      let env := clPush env
      let (items, env) := clStmts env items
      let (cleans, env) := clPop env
      (.compound (items ++ cleans), env)
  | .if_ c t eo =>
      let (c, env) := clExpr env c
      let (t, env) := clStmt env t
      let (eo, env) := clStmtOpt env eo
      (.if_ c t eo, env)
  | .while_ c b =>
      let k := env.scopes.length
      let env := { env with jumps := { kBreak := some k, kCont := some k } :: env.jumps }
      let (c, env) := clExpr env c
      let (b, env) := clStmt env b
      (.while_ c b, { env with jumps := env.jumps.tail })
  | .doWhile b c =>
      let k := env.scopes.length
      let env := { env with jumps := { kBreak := some k, kCont := some k } :: env.jumps }
      let (b, env) := clStmt env b
      let (c, env) := clExpr env c
      (.doWhile b c, { env with jumps := env.jumps.tail })
  | .for_ init cond step body =>
      match init with
      | some (.compound items) =>
          -- the init declaration scope: it encloses the loop body; its cleanups run when
          -- the loop is exited (also via `break`), not per iteration
          let env1 := clPush env
          let (items, env1) := clStmts env1 items
          let env1 := { env1 with jumps := { kBreak := some (env1.scopes.length - 1),
                                              kCont := some env1.scopes.length } :: env1.jumps }
          let (cond, env1) := clExprOpt env1 cond
          let (step, env1) := clExprOpt env1 step
          let (body, env1) := clStmt env1 body
          let (cleans, env1) := clPop env1
          (.compound (.for_ (some (.compound items)) cond step body :: cleans), env1)
      | _ =>
          let k := env.scopes.length
          let env := { env with jumps := { kBreak := some k, kCont := some k } :: env.jumps }
          let (init, env) := clStmtOpt env init
          let (cond, env) := clExprOpt env cond
          let (step, env) := clExprOpt env step
          let (body, env) := clStmt env body
          (.for_ init cond step body, { env with jumps := env.jumps.tail })
  | .switch_ e b cs hd =>
      let k := env.scopes.length
      let env := { env with jumps := { kBreak := some k, kCont := none } :: env.jumps }
      let (e, env) := clExpr env e
      let (b, env) := clStmt env b
      (.switch_ e b cs hd, { env with jumps := env.jumps.tail })
  | .case_ v b => let (b, env) := clStmt env b; (.case_ v b, env)
  | .caseRange lo hi b => let (b, env) := clStmt env b; (.caseRange lo hi b, env)
  | .default_ b => let (b, env) := clStmt env b; (.default_ b, env)
  | .return_ eo =>
      let cleans := List.flatten (env.scopes.map fun sc => clCalls env.vars sc.ids)
      let (eo, env) := clExprOpt env eo
      match eo with
      | some v =>
          let ty := v.ty.unqual
          let (tmp, env) := clTmp env ty
          let v := if v.ty == ty then v else mkCast .noop v ty
          let lhs := mkExpr (.var (.local tmp)) ty v.loc
          let rd := mkExpr (.var (.local tmp)) ty v.loc
          (.compound ([.expr (mkExpr (.assign lhs v) ty v.loc)] ++ cleans ++ [.return_ (some rd)]), env)
      | none => (.compound (cleans ++ [.return_ none]), env)
  | .break_ =>
      let cleans := match env.jumps.find? (fun j => j.kBreak.isSome) with
        | some j => clCleansFrom env j.kBreak.get!
        | none => []
      (.compound (cleans ++ [.break_]), env)
  | .continue_ =>
      let cleans := match env.jumps.find? (fun j => j.kCont.isSome) with
        | some j => clCleansFrom env j.kCont.get!
        | none => []
      (.compound (cleans ++ [.continue_]), env)
  | .goto_ l =>
      let cleans := match env.labels.find? (fun p => p.1 == l) with
        | some (_, sids) =>
            List.flatten ((env.scopes.filter (fun sc => !(sids.contains sc.sid))).map
              fun sc => clCalls env.vars sc.ids)
        | none => []
      (.compound (cleans ++ [.goto_ l]), env)
  | .label nm b =>
      let env := { env with labels := (nm, env.scopes.map (·.sid)) :: env.labels }
      let (b, env) := clStmt env b
      (.label nm b, env)
  | .null | .asm _ | .marker _ => (s, env)
end

/-- Rewrite one function that declares `cleanup` objects. -/
private def clExpandFunc (tu : TUnit) (tags : TagTable) (fd : TFunction) (ents : List Ent) :
    SemaM TFunction := do
  let vars ← clCollect tu fd ents
  if vars.isEmpty then
    return fd
  let env0 : ClEnv := { vars := vars, nextTmp := fd.locals.size }
  let env1 := (clStmt env0 fd.body).2
  let (body, env2) := clStmt { env0 with labels := env1.labels } fd.body
  let newLocals : Array LocalVar := (env2.tmps.reverse.map fun p =>
    ({ name := s!"cleanup.tmp.{p.2}", ty := p.1, align := (p.1.alignOf? tags).getD 8 } : LocalVar)).toArray
  -- declare the hidden return-value temporaries at function entry so lowering
  -- allocates their slots (they are referenced from the rewritten `return`s)
  let decls : List TStmt :=
    (env2.tmps.reverse.map fun p => (TStmt.declLocal p.2 none : TStmt))
  let body := TStmt.compound (decls ++ [body])
  return { fd with body := body, locals := fd.locals ++ newLocals }

/-- The `cleanup` requirements: `(enclosing function, entity)` pairs of every block-scope
    declaration with the attribute, in declaration order. -/
private def cleanupReqs (ast : AST.TranslationUnit) : List (String × Ent) :=
  (ast.decls.flatMap fun ed =>
      match ed with
      | .funcDef _ _ d body _ => bodyEnts d [] body
      | .funcDefKR _ _ d krDecls body _ => bodyEnts d krDecls body
      | _ => []).filter fun p => (cleanupAttrOf p.2.attrs).isSome

/-- Group the requirements by enclosing function (first-appearance order). -/
private def clGroup (groups : List (String × List Ent)) (fn : String) (e : Ent) :
    List (String × List Ent) :=
  if groups.any (fun g => g.1 == fn) then
    groups.map (fun g => if g.1 == fn then (g.1, g.2 ++ [e]) else g)
  else groups ++ [(fn, [e])]

/-- Rewrite every function that declares `cleanup` objects; warn about the attribute on
    entities the pass does not expand (file-scope objects, functions, parameters). -/
private def expandCleanups (ast : AST.TranslationUnit) (tu : TUnit) : SemaM TUnit := do
  let reqs := cleanupReqs ast
  -- the attribute on entities the pass does not expand (file-scope objects,
  -- functions) is ignored with a warning, whether or not any body needs work
  for ed in ast.decls do
    match ed with
    | .funcDef attrs specs d _ _ =>
        if let some e := entOf (attrs ++ specAttrs specs) d then
          if (cleanupAttrOf e.attrs).isSome then
            warnFlag "attributes" e.loc "'cleanup' attribute ignored"
    | .funcDefKR attrs specs d _ _ _ =>
        if let some e := entOf (attrs ++ specAttrs specs) d then
          if (cleanupAttrOf e.attrs).isSome then
            warnFlag "attributes" e.loc "'cleanup' attribute ignored"
    | .decl d =>
        for e in entsOfDecl d do
          if (cleanupAttrOf e.attrs).isSome then
            warnFlag "attributes" e.loc "'cleanup' attribute ignored"
    | _ => pure ()
  if reqs.isEmpty then
    return tu
  let mut tu := tu
  let mut groups : List (String × List Ent) := []
  for p in reqs do
    groups := clGroup groups p.1 p.2
  for g in groups do
    if let some fd := tu.funcs.find? (fun f => f.name == g.1) then
      let fd' ← clExpandFunc tu tu.tags fd g.2
      tu := { tu with funcs := tu.funcs.map (fun f => if f.name == g.1 then fd' else f) }
  return tu

/-- The attribute-warning findings of one function body. -/
private def attrFindings (tbl : List AttrWarn) (fd : TFunction) : Array AttrFinding :=
  let fs : TStmt → Array AttrFinding → Array AttrFinding := fun s acc =>
    match s with
    | .expr e =>
        match discardedCall? tbl e with
        | some (name, loc) => acc.push (.unusedResult loc name)
        | none => acc
    | _ => acc
  let fe : TExpr → Array AttrFinding → Array AttrFinding := fun e acc =>
    match e.kind with
    | .var (.global name) =>
        match warnEnt? tbl name with
        | some w => if w.deprecated.isSome then acc.push (.deprecatedRef e.loc name) else acc
        | none => acc
    | .call f args =>
        match (lintStripConv f).kind with
        | .var (.global name) =>
            match warnEnt? tbl name with
            | some w => if w.nonnull.isSome then acc ++ nonnullFindings w args else acc
            | none => acc
        | _ => acc
    | _ => acc
  lintWalkStmt fs fe fd.body #[]

/-! ## GNU asm labels on declarations (PH3-ASMLABEL)

    `__asm__("sym")` after a declarator sets the assembler symbol of the declared function or
    object (GNU extension). The parser attaches it to the declarator as an internal attribute
    (namespace `""`, name `asm`) — a spelling no user-written attribute can produce — and this
    pass applies it to the typed TU: every declaration of the same entity must carry the same
    label (GCC merge semantics: the label of the last declaration applies to all uses, even
    earlier ones), and all references (calls, address-of, address constants in initializers)
    are rewritten to the new symbol. -/

/-- The assembler symbol requested by a GNU asm label (`__asm__("sym")`). -/
private def asmLabelOf (attrs : List AST.Attr) : Option String :=
  match attrs.find? (fun a => a.ns == some "" && a.name == "asm") with
  | some a =>
      match a.args with
      | some toks =>
          let units := toks.toList.flatMap fun t =>
            match t.kind with | .strLit _ u => u.toList | _ => []
          if units.isEmpty then none else some (attrString (Array.mk units))
      | none => none
  | none => none

private def hasStorageClass (specs : List AST.DeclSpec) (k : AST.StorageClass) : Bool :=
  specs.any fun s => match s with | .storage c => c == k | _ => false

/-- One labeled declaration found in the AST. -/
private structure LabelDecl where
  /-- declared (source) name -/
  name : String
  /-- requested assembler symbol -/
  label : String
  /-- source location of the declarator (matches `TGlobal.loc` of a block-scope static) -/
  loc : SrcLoc
  /-- declared inside a function body (block-scope `static` object) -/
  isBlockStatic : Bool

/-- The labeled entity of one declarator, if any. Only entities with an assembler symbol are
    renamed: functions (any scope) and objects with static storage duration. Block-scope
    `static` objects keep a fresh internal symbol (`name.N`), matched by location; `extern`
    block-scope objects use the source name; automatic objects have no symbol and are ignored. -/
private def labelDecl (inBlock : Bool) (specs : List AST.DeclSpec) (d : AST.Declarator) :
    Option LabelDecl :=
  match d.name, asmLabelOf d.attrs with
  | some name, some label =>
      let isFunc := match d.derived with
        | .func _ _ _ :: _ => true
        | .funcOld _ _ :: _ => true
        | _ => false
      let isStatic := hasStorageClass specs .static
      if isFunc || !inBlock || isStatic || hasStorageClass specs .extern then
        some { name := name, label := label, loc := d.loc,
               isBlockStatic := inBlock && !isFunc && isStatic }
      else none
  | _, none => none
  | none, _ => none

mutual
/-- The labeled declarators inside an initializer (statement expressions may contain
    declarations). -/
private partial def labelOfInit (inBlock : Bool) (i : AST.Initializer) : List LabelDecl :=
  match i with
  | .expr e => labelOfExpr inBlock e
  | .list items _ => items.flatMap fun p => labelOfInit inBlock p.2

/-- Statement expressions are the only expressions that can contain declarations. -/
private partial def labelOfExpr (inBlock : Bool) (e : AST.Expr) : List LabelDecl :=
  match e with
  | .stmtExpr items _ => labelOfItems inBlock items
  | _ => []

private partial def labelOfItems (inBlock : Bool) (items : List AST.BlockItem) : List LabelDecl :=
  items.flatMap fun it =>
    match it with
    | .decl d => labelOfDecl inBlock d
    | .stmt s => labelOfStmt inBlock s
    | _ => []

private partial def labelOfDecl (inBlock : Bool) (d : AST.Decl) : List LabelDecl :=
  match d with
  | .normal _ specs inits _ =>
      inits.flatMap fun i =>
        (labelDecl inBlock specs i.decl).toList ++ (i.init.map (labelOfInit inBlock)).getD []
  | _ => []

private partial def labelOfStmt (inBlock : Bool) (s : AST.Stmt) : List LabelDecl :=
  match s with
  | .compound items _ => labelOfItems inBlock items
  | .labeled _ _ s _ => labelOfStmt inBlock s
  | .case_ _ s _ | .caseRange _ _ s _ => labelOfStmt inBlock s
  | .default_ s _ => labelOfStmt inBlock s
  | .if_ _ c t e _ =>
      labelOfExpr inBlock c ++ labelOfStmt inBlock t ++ (e.map (labelOfStmt inBlock)).getD []
  | .while_ _ c b _ => labelOfExpr inBlock c ++ labelOfStmt inBlock b
  | .doWhile _ b c _ => labelOfStmt inBlock b ++ labelOfExpr inBlock c
  | .for_ _ init c st b _ =>
      labelOfForInit inBlock init ++ (c.map (labelOfExpr inBlock)).getD [] ++
        (st.map (labelOfExpr inBlock)).getD [] ++ labelOfStmt inBlock b
  | .switch_ _ e b _ => labelOfExpr inBlock e ++ labelOfStmt inBlock b
  | .return_ e _ => (e.map (labelOfExpr inBlock)).getD []
  | .expr _ e _ => (e.map (labelOfExpr inBlock)).getD []
  | .asm a _ => (a.outputs ++ a.inputs).flatMap fun o => labelOfExpr inBlock o.e
  | _ => []

private partial def labelOfForInit (inBlock : Bool) (fi : AST.ForInit) : List LabelDecl :=
  match fi with
  | .none => []
  | .expr e => labelOfExpr inBlock e
  | .decl d => labelOfDecl inBlock d

end

/-- The labeled declarations of the translation unit, in source order. -/
private def collectLabels (ast : AST.TranslationUnit) : List LabelDecl :=
  ast.decls.flatMap fun ed =>
    match ed with
    | .funcDef _ specs d body _ => (labelDecl false specs d).toList ++ labelOfStmt true body
    | .funcDefKR _ specs d kr body _ =>
        (labelDecl false specs d).toList ++ kr.flatMap (labelOfDecl true) ++ labelOfStmt true body
    | .decl d => labelOfDecl false d
    | .asm _ _ => []

/-- Rename the symbol of a reference to a named entity (locals are untouched). -/
private def renSymRef (ren : String -> String) : SymRef -> SymRef
  | .local id => .local id
  | .global sym => .global (ren sym)

/-- Rename the symbol inside an address constant in a static initializer. -/
private def renDataItem (ren : String -> String) (d : DataItem) : DataItem :=
  match d with
  | .addr sym addend sz => .addr (ren sym) addend sz
  | _ => d


mutual
/-- Rewrite every symbol reference in a typed expression to its asm label. -/
private partial def renExpr (ren : String -> String) (e : TExpr) : TExpr :=
  .mk (renKind ren e.kind) e.ty e.loc

private partial def renKind (ren : String -> String) : TExprKind -> TExprKind
  | .intConst v => .intConst v
  | .floatConst f => .floatConst f
  | .decConst k bits => .decConst k bits
  | .strLit sym => .strLit sym
  | .var sym => .var (renSymRef ren sym)
  | .unary op e => .unary op (renExpr ren e)
  | .binary op a b => .binary op (renExpr ren a) (renExpr ren b)
  | .cmp op a b => .cmp op (renExpr ren a) (renExpr ren b)
  | .ptrAdd p i negate elemSize vlaElemSize => .ptrAdd (renExpr ren p) (renExpr ren i) negate elemSize (vlaElemSize.map (renExpr ren))
  | .ptrDiff a b elemSize vlaElemSize => .ptrDiff (renExpr ren a) (renExpr ren b) elemSize (vlaElemSize.map (renExpr ren))
  | .logAnd a b => .logAnd (renExpr ren a) (renExpr ren b)
  | .logOr a b => .logOr (renExpr ren a) (renExpr ren b)
  | .cond c t e => .cond (renExpr ren c) (renExpr ren t) (renExpr ren e)
  | .comma a b => .comma (renExpr ren a) (renExpr ren b)
  | .assign lhs rhs => .assign (renExpr ren lhs) (renExpr ren rhs)
  | .compoundAssign op lhs rhs compTy ptrElemSize => .compoundAssign op (renExpr ren lhs) (renExpr ren rhs) compTy ptrElemSize
  | .incDec pre inc e delta => .incDec pre inc (renExpr ren e) delta
  | .cast kind e => .cast kind (renExpr ren e)
  | .addrOf e => .addrOf (renExpr ren e)
  | .deref e => .deref (renExpr ren e)
  | .member base offset bitField => .member (renExpr ren base) offset bitField
  | .call f args => .call (renExpr ren f) (args.map (renExpr ren))
  | .compoundLit obj init => .compoundLit (renSymRef ren obj) (renInit ren init)
  | .vlaSizeof size => .vlaSizeof (renExpr ren size)
  | .vaArg ap => .vaArg (renExpr ren ap)
  | .builtin b args => .builtin b (args.map (renExpr ren))
  | .stmtExpr body result => .stmtExpr (body.map (renStmt ren)) (result.map (renExpr ren))

private partial def renStmt (ren : String -> String) : TStmt -> TStmt
  | .expr e => .expr (renExpr ren e)
  | .declLocal id init => .declLocal id (init.map (renInit ren))
  | .compound items => .compound (items.map (renStmt ren))
  | .if_ c t e => .if_ (renExpr ren c) (renStmt ren t) (e.map (renStmt ren))
  | .while_ c body => .while_ (renExpr ren c) (renStmt ren body)
  | .doWhile body c => .doWhile (renStmt ren body) (renExpr ren c)
  | .for_ init cond step body => .for_ (init.map (renStmt ren)) (cond.map (renExpr ren)) (step.map (renExpr ren)) (renStmt ren body)
  | .switch_ e body cases hasDefault => .switch_ (renExpr ren e) (renStmt ren body) cases hasDefault
  | .case_ v s => .case_ v (renStmt ren s)
  | .caseRange lo hi s => .caseRange lo hi (renStmt ren s)
  | .default_ s => .default_ (renStmt ren s)
  | .break_ => .break_
  | .continue_ => .continue_
  | .return_ e => .return_ (e.map (renExpr ren))
  | .goto_ label => .goto_ label
  | .label name s => .label name (renStmt ren s)
  | .null => .null
  | .asm a => .asm (renAsm ren a)
  | .marker m => .marker m

private partial def renInit (ren : String -> String) : TInit -> TInit
  | .mk z items => .mk z (items.map (renItem ren))

private partial def renItem (ren : String -> String) : InitItem -> InitItem
  | .store off e bf => .store off (renExpr ren e) bf
  | .string off u sz c => .string off u sz c

private partial def renAsm (ren : String -> String) (a : TAsm) : TAsm :=
  { a with outputs := a.outputs.map (renAsmOperand ren), inputs := a.inputs.map (renAsmOperand ren) }

private partial def renAsmOperand (ren : String -> String) (o : TAsmOperand) : TAsmOperand :=
  { o with e := renExpr ren o.e }
end

/-- Apply the collected asm labels to the typed unit: rename the symbols of the labeled
    functions and objects and rewrite every reference to them. -/
private def applyAsmLabels (ast : AST.TranslationUnit) (tu : TUnit) : SemaM TUnit := do
  let lds := collectLabels ast
  if lds.isEmpty then return tu
  -- Block-scope static objects get a fresh internal symbol (`name.N`); match them by
  -- declarator location, like the entity pass does.
  let statMap : List (String × String) :=
    tu.globals.flatMap fun g =>
      lds.filterMap fun ld =>
        if ld.isBlockStatic && g.loc == ld.loc &&
           (g.name == ld.name || g.name.startsWith (ld.name ++ ".")) then
          some (g.name, ld.label)
        else none
  -- Named entities: every declaration of one name must agree on the label.
  let mut named : List (String × String) := []
  let mut conflict := false
  for ld in lds.filter (fun ld => !ld.isBlockStatic) do
    match named.lookup ld.name with
    | none => named := (ld.name, ld.label) :: named
    | some prev =>
        if prev != ld.label then
          conflict := true
          recordError
            { loc := ld.loc, severity := .error,
              msg := s!"asm label '{ld.label}' conflicts with a previous declaration of '{ld.name}'" }
  if conflict then return tu
  let ren : String -> String := fun n =>
    match statMap.lookup n with
    | some l => l
    | none =>
      match named.lookup n with
      | some l => l
      | none => n
  -- The target of `alias("X")` is resolved by *assembly* name (GCC semantics): renaming
  -- the target through the C name would silently retarget the alias.  If X is the C name
  -- of an entity that carries an asm label and no symbol's assembly name is exactly X,
  -- the alias is undefined.
  for (src, tgt) in tu.aliases do
    if (named.lookup tgt).isSome &&
       !(tu.funcs.any (fun f => ren f.name == tgt) ||
         tu.globals.any (fun g => ren g.name == tgt)) then
      let loc := (lds.filter (fun ld => ld.name == tgt)).head?.map (·.loc)
      recordError
        { loc := loc.getD default, severity := .error,
          msg := s!"'{src}' aliased to undefined symbol '{tgt}'" }
  return {
    tu with
    globals := tu.globals.map fun g =>
      { g with name := ren g.name,
               init := g.init.map fun items => items.map (renDataItem ren) },
    funcs := tu.funcs.map fun f =>
      { f with name := ren f.name, body := renStmt ren f.body },
    externs := tu.externs.map ren,
    weakRefs := tu.weakRefs.map ren,
    formats := tu.formats.map fun fa => { fa with func := ren fa.func },
    aliases := tu.aliases.map fun p => (ren p.1, p.2),
  }

/-- The attribute post-pass (docs/PHASE2.md §Attributes): map the attributes of every
    declaration onto the typed unit, then emit the attribute warnings (task PH3-L1-WARN)
    of the function bodies. -/
def applyAttrs (ast : AST.TranslationUnit) (tu : TUnit) : SemaM TUnit := do
  let mut tu := tu
  for ed in ast.decls do
    tu ← walkExternal tu ed
  tu ← expandCleanups ast tu
  let pre := (← getOpts).preC23
  let tbl := allEnts ast |>.map (attrWarnOf pre)
  for fd in tu.funcs.foldl (fun acc f => acc ++ attrFindings tbl f) #[] do
    match fd with
    | .deprecatedRef loc name =>
        match warnEnt? tbl name with
        | some w =>
            match w.deprecated with
            | some "" => warnFlag "deprecated-declarations" loc s!"'{name}' is deprecated"
            | some msg => warnFlag "deprecated-declarations" loc (s!"'{name}' is deprecated: {msg}")
            | none => pure ()
        | none => pure ()
    | .unusedResult loc name =>
        match warnEnt? tbl name with
        | some w =>
          match w.nodiscard with
          | some msg =>
              let attr := if w.nodiscardAttr == "nodiscard" then "'nodiscard'" else "warn_unused_result"
              let base := s!"ignoring return value of '{name}', declared with attribute {attr}"
              warnFlag "unused-result" loc (if msg == "" then base else base ++ ": " ++ msg)
          | none => pure ()
        | none => pure ()
    | .nonnullArg loc name i =>
        warnFlag "nonnull" loc s!"argument {i} null where non-null expected (of '{name}')"
  applyAsmLabels ast tu

end C23.Sema

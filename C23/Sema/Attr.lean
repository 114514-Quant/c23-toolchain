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
  align : Option Nat := none
  secName : Option String := none
  alias : Option String := none
  format : Option (String × Nat × Nat) := none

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
    | .dtor => fx := { fx with dtor := true }
    | .ctor => fx := { fx with ctor := true }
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


/-- The entities declared inside a statement, in source order. -/
private partial def stmtEnts (s : AST.Stmt) : List Ent :=
  match s with
  | .compound items _ => items.flatMap itemEnts
  | .labeled _ _ s _ => stmtEnts s
  | .case_ _ s _ => stmtEnts s
  | .default_ s _ => stmtEnts s
  | .if_ _ _ t e _ => stmtEnts t ++ (e.map stmtEnts).getD []
  | .switch_ _ _ b _ => stmtEnts b
  | .while_ _ _ b _ => stmtEnts b
  | .doWhile _ b _ _ => stmtEnts b
  | .for_ _ init _ _ b _ =>
    (match init with | .decl d => entsOfDecl d | _ => []) ++ stmtEnts b
  | _ => []
where
  itemEnts (it : AST.BlockItem) : List Ent :=
    match it with
    | .decl d => entsOfDecl d
    | .stmt s => stmtEnts s
    | .label _ _ _ => []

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

/-- The attribute post-pass (docs/PHASE2.md §Attributes): map the attributes of every
    declaration onto the typed unit, then emit the attribute warnings (task PH3-L1-WARN)
    of the function bodies. -/
def applyAttrs (ast : AST.TranslationUnit) (tu : TUnit) : SemaM TUnit := do
  let mut tu := tu
  for ed in ast.decls do
    tu ← walkExternal tu ed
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
  return tu

end C23.Sema

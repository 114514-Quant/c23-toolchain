/-
  Tests.Unit.Impl.W2_SDECL — implementer-owned unit tests of task W2-SDECL (group "impl-w2-sdecl").
  Focused tests of `Sema.specsToType`, `Sema.applyDerived` and `Sema.analyzeDeclaration`
  (C23/Sema/Decl.lean).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_SDECL
open C23 C23.Test C23.TAST C23.Sema

/-! ## Helpers -/

private def H : SemaHooks := Sema.mkHooks 20

private def qInt (k : IntKind) : QType := QType.mk (.int k) {}
private def lit (n : Nat) : AST.Expr := .intLit n true false .none {}

/-- Run `specsToType` and extract the resulting `CType` (`none` on error). -/
private def specT (specs : List AST.DeclSpec) : Option CType :=
  match (specsToType H specs {}).run {} with
  | .ok p => some p.1.1.ty
  | .error _ => none

/-- Error message of `specsToType` (`none` on success). -/
private def specErr (specs : List AST.DeclSpec) : Option String :=
  match (specsToType H specs {}).run {} with
  | .ok _ => none
  | .error d => some d.msg

/-- Run `applyDerived` on a base type (`none` on error). -/
private def derivedT (base : QType) (ds : List AST.Derived) : Option CType :=
  match (applyDerived H base ds {}).run {} with
  | .ok p => some p.1.ty
  | .error _ => none

/-- Global object names created by a declaration (`none` on error). -/
private def globalNames (d : AST.Decl) : Option (List String) :=
  match (analyzeDeclaration H d).run {} with
  | .ok p => some (p.2.globals.toList.map (·.name))
  | .error _ => none

/-- Global object names after analyzing a whole TU, i.e. including the end-of-TU
    tentative-definition pass (§6.9.2). -/
private def globalNamesTU (ds : List AST.Decl) : Option (List String) :=
  let tu : AST.TranslationUnit := { decls := ds.map AST.ExternalDecl.decl }
  match (analyzeTU H tu).run {} with
  | .ok (_, st) => some (st.globals.toList.map (·.name))
  | .error _ => none

/-- Does the declaration succeed? -/
private def declOk (d : AST.Decl) : Bool :=
  match (analyzeDeclaration H d).run {} with
  | .ok _ => true
  | .error _ => false

/-- Does the declaration succeed inside a function body (block scope)? -/
private def declOkInFn (d : AST.Decl) : Bool :=
  let setup : SemaM Unit :=
    modify fun s => { s with fn := some { name := "f", retTy := qInt .int } }
  match (setup *> pushScope *> (analyzeDeclaration H d)).run {} with
  | .ok _ => true
  | .error _ => false

/-- Error message of a file-scope declaration (`none` on success). -/
private def declErr (d : AST.Decl) : Option String :=
  match (analyzeDeclaration H d).run {} with
  | .error e => some e.msg
  | .ok _ => none

/-- Error message of a declaration inside a function body (block scope; `none` on success). -/
private def declErrInFn (d : AST.Decl) : Option String :=
  let setup : SemaM Unit :=
    modify fun s => { s with fn := some { name := "f", retTy := qInt .int } }
  match (setup *> pushScope *> (analyzeDeclaration H d)).run {} with
  | .error e => some e.msg
  | .ok _ => none

/-- The chosen underlying kind of a non-fixed enum with enumerators `ens`. -/
private def enumUnder (ens : List AST.Enumerator) : Option (Option IntKind) :=
  let spec : AST.DeclSpec := .typeSpec (.enum [] (some "E") none (some ens) {})
  match (specsToType H [spec] {}).run {} with
  | .ok p => match p.1.1.ty with
    | .enum id => p.2.tags[id]? |>.map (fun ti => ti.enumUnderlying)
    | _ => none
  | .error _ => none

private def intSpec : AST.DeclSpec := .typeSpec .int

/-- `specs name;` at file scope. -/
private def fileDecl (specs : List AST.DeclSpec) (name : String) : AST.Decl :=
  .normal [] specs [{ decl := { name := some name, loc := {}, derived := [], attrs := [] },
                       init := none }] {}

/-- `specs name = 5;` at file scope. -/
private def fileDeclInit (specs : List AST.DeclSpec) (name : String) : AST.Decl :=
  .normal [] specs [{ decl := { name := some name, loc := {}, derived := [], attrs := [] },
                       init := some (.expr (lit 5)) }] {}

/-- `specs name;` at file scope with the given declarator derivations. -/
private def fileDeclD (specs : List AST.DeclSpec) (name : String)
    (derived : List AST.Derived) : AST.Decl :=
  .normal [] specs [{ decl := { name := some name, loc := {}, derived := derived, attrs := [] },
                       init := none }] {}

/-- An enumerator `name = v` (or without a value when `v = none`). -/
private def en (name : String) (v : Option Nat) : AST.Enumerator :=
  { name := name, attrs := [], value := v.map (fun n => lit n), loc := {} }

/-! ## Cases -/

def cases : List Case := [
  -- type specifier combinations (§6.7.2.2)
  eq "sdecl: int" (fun _ => specT [.typeSpec .int]) (some (.int .int)),
  eq "sdecl: unsigned" (fun _ => specT [.typeSpec .unsigned]) (some (.int .uint)),
  eq "sdecl: unsigned int" (fun _ => specT [.typeSpec .unsigned, .typeSpec .int])
    (some (.int .uint)),
  eq "sdecl: signed char" (fun _ => specT [.typeSpec .signed, .typeSpec .char])
    (some (.int .schar)),
  eq "sdecl: unsigned char" (fun _ => specT [.typeSpec .unsigned, .typeSpec .char])
    (some (.int .uchar)),
  eq "sdecl: char" (fun _ => specT [.typeSpec .char]) (some (.int .char)),
  eq "sdecl: short" (fun _ => specT [.typeSpec .short]) (some (.int .short)),
  eq "sdecl: unsigned short" (fun _ => specT [.typeSpec .unsigned, .typeSpec .short])
    (some (.int .ushort)),
  eq "sdecl: long" (fun _ => specT [.typeSpec .long]) (some (.int .long)),
  eq "sdecl: unsigned long" (fun _ => specT [.typeSpec .unsigned, .typeSpec .long])
    (some (.int .ulong)),
  eq "sdecl: long long" (fun _ => specT [.typeSpec .long, .typeSpec .long])
    (some (.int .llong)),
  eq "sdecl: unsigned long long"
    (fun _ => specT [.typeSpec .unsigned, .typeSpec .long, .typeSpec .long])
    (some (.int .ullong)),
  eq "sdecl: float" (fun _ => specT [.typeSpec .float]) (some (.float .float)),
  eq "sdecl: double" (fun _ => specT [.typeSpec .double]) (some (.float .double)),
  eq "sdecl: long double" (fun _ => specT [.typeSpec .long, .typeSpec .double])
    (some (.float .longDouble)),
  eq "sdecl: bool" (fun _ => specT [.typeSpec .bool]) (some (.int .bool)),
  eq "sdecl: void" (fun _ => specT [.typeSpec .void]) (some .void),
  eq "sdecl: _BitInt(24)"
    (fun _ => specT [.typeSpec (.bitInt (lit 24))])
    (some (.int (.bitInt true 24))),
  eq "sdecl: missing type specifier" (fun _ => specErr []) (some "missing type specifier"),
  eq "sdecl: invalid combination"
    (fun _ => specErr [.typeSpec .float, .typeSpec .double])
    (some "invalid combination of type specifiers"),
  -- declarators (§6.7.6)
  eq "sdecl: pointer to int"
    (fun _ => derivedT (qInt .int) [.pointer [] []])
    (some (.pointer (qInt .int))),
  eq "sdecl: array of int"
    (fun _ => derivedT (qInt .int) [.array [] false (.expr (lit 3)) []])
    (some (.array (qInt .int) (.known 3))),
  eq "sdecl: array of unknown size"
    (fun _ => derivedT (qInt .int) [.array [] false .none []])
    (some (.array (qInt .int) .unknown)),
  eq "sdecl: function returning int"
    (fun _ => derivedT (qInt .int) [.func [] false []])
    (some (.func (qInt .int) [] false true)),
  -- file-scope objects (§6.9.2): a tentative definition defers its storage to the end of the TU
  -- (updated by W4-SDECL: the old vectors expected immediate storage, which contradicts §6.9.2)
  eq "sdecl: file-scope definition"
    (fun _ => globalNames (fileDeclInit [intSpec] "x")) (some ["x"]),
  eq "sdecl: tentative definition defers storage"
    (fun _ => globalNames (fileDecl [intSpec] "x")) (some []),
  eq "sdecl: static file-scope object defers storage"
    (fun _ => globalNames (fileDecl [.storage .static, intSpec] "x")) (some []),
  eq "sdecl: end-of-TU tentative definition"
    (fun _ => globalNamesTU [fileDecl [intSpec] "x"]) (some ["x"]),
  eq "sdecl: end-of-TU static file-scope object"
    (fun _ => globalNamesTU [fileDecl [.storage .static, intSpec] "x"]) (some ["x"]),
  -- other declaration forms
  check "sdecl: static_assert passes"
    (fun _ => declOk (.staticAssert (lit 1) none {})),
  check "sdecl: typedef declaration"
    (fun _ => declOk (fileDecl [.storage .typedef, intSpec] "T")),
  check "sdecl: constexpr declaration"
    (fun _ => declOk (fileDeclInit [.storage .constexpr, intSpec] "c")),
  check "sdecl: auto inference"
    (fun _ => declOkInFn (fileDeclInit [.storage .auto] "a")),
  check "sdecl: block-scope static"
    (fun _ => declOkInFn (fileDecl [.storage .static, intSpec] "s")),
  check "sdecl: block-scope extern"
    (fun _ => declOkInFn (fileDecl [.storage .extern, intSpec] "e")),
  -- qualifiers (§6.7.3): restrict only on pointer types
  eq "sdecl: restrict on non-pointer rejected"
    (fun _ => declErr (fileDecl [.qual .restrict, intSpec] "x"))
    (some "restrict qualifier on a non-pointer type"),
  check "sdecl: restrict on pointer accepted"
    (fun _ => declOk (fileDeclD [intSpec] "p" [.pointer [.restrict] []])),
  check "restrict in specifiers of a pointer accepted"
    (fun _ => declOk (fileDeclD [.qual .restrict, intSpec] "p" [.pointer [] []])),
  -- storage classes at file scope (§6.9p2)
  eq "sdecl: file-scope register rejected"
    (fun _ => declErr (fileDecl [.storage .register, intSpec] "x"))
    (some "storage class not allowed at file scope"),
  eq "sdecl: file-scope auto rejected"
    (fun _ => declErr (fileDecl [.storage .auto, intSpec] "x"))
    (some "storage class not allowed at file scope"),
  check "sdecl: block-scope register accepted"
    (fun _ => declOkInFn (fileDecl [.storage .register, intSpec] "x")),
  -- thread_local at block scope (§6.7.1p5)
  eq "sdecl: block-scope thread_local without static rejected"
    (fun _ => declErrInFn (fileDecl [.storage .threadLocal, intSpec] "t"))
    (some "_Thread_local at block scope requires static or extern storage"),
  check "sdecl: block-scope static thread_local accepted"
    (fun _ => declOkInFn (fileDecl [.storage .static, .storage .threadLocal, intSpec] "t")),
  check "sdecl: block-scope extern thread_local accepted"
    (fun _ => declOkInFn (fileDecl [.storage .extern, .storage .threadLocal, intSpec] "t")),
  -- function declarations at block scope (§6.7.1p6)
  eq "block-scope static function declaration rejected"
    (fun _ => declErrInFn (fileDeclD [.storage .static, intSpec] "g" [.func [] false []]))
    (some "storage class not allowed in a block-scope function declaration"),
  check "block-scope extern function declaration accepted"
    (fun _ => declOkInFn (fileDeclD [.storage .extern, intSpec] "g" [.func [] false []])),
  check "block-scope function declaration without storage accepted"
    (fun _ => declOkInFn (fileDeclD [intSpec] "g" [.func [] false []])),
  -- empty declarator list (§6.7.9p2 / keyword-as-identifier diagnostics)
  eq "no declarator rejected" (fun _ => declErr (.normal [] [intSpec] [] {}))
    (some "declaration does not declare anything"),
  check "struct forward declaration accepted"
    (fun _ => declOk (.normal [] [.typeSpec (.record false [] (some "S") none {})] [] {})),
  check "union forward declaration accepted"
    (fun _ => declOk (.normal [] [.typeSpec (.record true [] (some "U") none {})] [] {})),
  check "enum forward declaration accepted"
    (fun _ => declOk (.normal [] [.typeSpec (.enum [] (some "E") none none {})] [] {})),
  -- enum underlying type (GCC-compatible: unsigned when all enumerators are non-negative)
  eq "non-negative enum underlying is unsigned"
    (fun _ => enumUnder [en "A" (some 0), en "B" (some 2)]) (some (some .uint)),
    eq "negative enum underlying is int"
    (fun _ => enumUnder [en "A" (some 0),
      { name := "B", attrs := [], value := some (AST.Expr.unary .neg (lit 1) {}), loc := {} }])
    (some (some .int)),
  eq "large non-negative enum underlying is unsigned"
    (fun _ => enumUnder [en "A" (some 3000000000)]) (some (some .uint))
]

def group : Group := { name := "impl-w2-sdecl", cases := cases }

end Tests.Unit.Impl.W2_SDECL

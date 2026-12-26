/-
  C23.Core.AST — LOCKED CORE CONTRACT.
  Syntactic abstract syntax tree produced by the parser (Annex A grammar of ISO/IEC 9899:2024).
  No types are resolved here; Sema turns this into the typed AST (C23.Core.TAST).

  Declarators are flattened: `name` plus a list of derivations ordered from the identifier outward.
  Example: `int *a[3]`  ⇒  name = a, derived = [array 3, pointer]   ("a is array[3] of pointer to int")
           `int (*fp)(int)` ⇒ name = fp, derived = [pointer, func [int]]   ("fp is pointer to function(int) returning int")
-/
import C23.Core.Token

namespace C23.AST

set_option maxHeartbeats 4000000

/-- `[[ns::name(args)]]` — `args` are the raw balanced tokens between the parentheses (if present). -/
structure Attr where
  ns : Option String := none
  name : String
  args : Option (Array Token) := none
  loc : SrcLoc := {}
  deriving Repr, BEq, Inhabited

inductive StorageClass where
  | auto | constexpr | extern | register | static | threadLocal | typedef
  deriving Repr, BEq, Inhabited, DecidableEq

inductive TypeQual where
  | const | restrict | volatile | atomic
  deriving Repr, BEq, Inhabited, DecidableEq

inductive FuncSpec where
  | inline | noreturn
  deriving Repr, BEq, Inhabited, DecidableEq

inductive UnaryOp where
  | plus | neg | bitNot | logNot | deref | addrOf
  | preInc | preDec | postInc | postDec
  deriving Repr, BEq, Inhabited, DecidableEq

inductive BinaryOp where
  | mul | div | mod | add | sub | shl | shr
  | lt | gt | le | ge | eq | ne
  | bitAnd | bitXor | bitOr | logAnd | logOr
  deriving Repr, BEq, Inhabited, DecidableEq

mutual
  inductive Expr where
    | ident (name : String) (loc : SrcLoc)
    | intLit (value : Nat) (decimal : Bool) (unsignedSuffix : Bool) (size : IntSize) (loc : SrcLoc)
    | floatLit (value : FloatConst) (suffix : FloatSuffix) (loc : SrcLoc)
    | charLit (enc : Encoding) (value : Int) (loc : SrcLoc)
    | strLit (enc : Encoding) (units : Array Nat) (loc : SrcLoc)
    | boolLit (value : Bool) (loc : SrcLoc)
    | nullptr (loc : SrcLoc)
    /-- `_Generic(ctrl, T1: e1, default: e)` — `none` type = `default`. -/
    | generic (ctrl : Expr) (assocs : List (Option TypeName × Expr)) (loc : SrcLoc)
    | unary (op : UnaryOp) (e : Expr) (loc : SrcLoc)
    | binary (op : BinaryOp) (a b : Expr) (loc : SrcLoc)
    /-- `a = b` (op = none) or compound assignment `a op= b`. -/
    | assign (op : Option BinaryOp) (a b : Expr) (loc : SrcLoc)
    | cond (c t e : Expr) (loc : SrcLoc)
    | comma (a b : Expr) (loc : SrcLoc)
    | cast (tn : TypeName) (e : Expr) (loc : SrcLoc)
    | sizeofExpr (e : Expr) (loc : SrcLoc)
    | sizeofType (tn : TypeName) (loc : SrcLoc)
    | alignofType (tn : TypeName) (loc : SrcLoc)
    | call (f : Expr) (args : List Expr) (loc : SrcLoc)
    | index (a i : Expr) (loc : SrcLoc)
    /-- `e.name` (arrow = false) or `e->name` (arrow = true). -/
    | member (e : Expr) (name : String) (arrow : Bool) (loc : SrcLoc)
    /-- Compound literal `(storage-class-specifiers type-name){ ... }` (C23 allows storage classes). -/
    | compoundLit (storage : List StorageClass) (tn : TypeName) (init : Initializer) (loc : SrcLoc)
    /-- `__builtin_va_arg(ap, T)` -/
    | vaArg (ap : Expr) (tn : TypeName) (loc : SrcLoc)
    /-- `__builtin_offsetof(T, a.b[2].c)` -/
    | offsetOf (tn : TypeName) (path : List Designator) (loc : SrcLoc)
    /-- Phase 2 (GNU): statement expression `({ block-items })`; its value is that of the last
        item when it is an expression statement (docs/PHASE2.md §GNU). -/
    | stmtExpr (items : List BlockItem) (loc : SrcLoc)
    /-- Phase 2 (GNU): `__alignof__ expr` / `_Alignof(expr)` / `alignof(expr)` applied to an expression. -/
    | alignofExpr (e : Expr) (loc : SrcLoc)
    /-- Phase 2 (GNU): `__builtin_types_compatible_p(T1, T2)`; semantics in `Sema/GnuExpr.lean`. -/
    | typesCompatible (t1 t2 : TypeName) (loc : SrcLoc)
    /-- Phase 2 (GNU): `__builtin_choose_expr(c, e1, e2)`; semantics in `Sema/GnuExpr.lean`. -/
    | chooseExpr (c e1 e2 : Expr) (loc : SrcLoc)
    deriving Repr, BEq, Inhabited

  inductive Designator where
    | index (e : Expr)
    | field (name : String)
    deriving Repr, BEq, Inhabited

  inductive Initializer where
    | expr (e : Expr)
    /-- `{ [designators =] init, ... }`; `{}` is the C23 empty initializer. -/
    | list (items : List (List Designator × Initializer)) (loc : SrcLoc)
    deriving Repr, BEq, Inhabited

  inductive TypeSpec where
    | void | char | short | int | long | float | double | signed | unsigned | bool | complex
    | decimal32 | decimal64 | decimal128
    | bitInt (width : Expr)
    /-- `_Atomic ( type-name )` -/
    | atomic (tn : TypeName)
    /-- struct/union specifier; `members = none` means no body (reference/forward declaration). -/
    | record (isUnion : Bool) (attrs : List Attr) (tag : Option String) (members : Option (List MemberDecl)) (loc : SrcLoc)
    /-- enum specifier with optional fixed underlying type (C23 `enum E : T`). -/
    | enum (attrs : List Attr) (tag : Option String) (underlying : Option TypeName) (enumerators : Option (List Enumerator)) (loc : SrcLoc)
    | typedefName (name : String) (loc : SrcLoc)
    | typeofExpr (e : Expr) (unqual : Bool)
    | typeofType (tn : TypeName) (unqual : Bool)
    /-- `__builtin_va_list` -/
    | vaList
    deriving Repr, BEq, Inhabited

  inductive AlignSpec where
    | type (tn : TypeName)
    | expr (e : Expr)
    deriving Repr, BEq, Inhabited

  inductive DeclSpec where
    | storage (s : StorageClass)
    | typeSpec (t : TypeSpec)
    | qual (q : TypeQual)
    | funcSpec (f : FuncSpec)
    | align (a : AlignSpec)
    /-- Attribute specifier sequence that appertains to the type (after the declaration specifiers). -/
    | attrs (as : List Attr)
    deriving Repr, BEq, Inhabited

  inductive ArraySize where
    | none                 -- []
    | expr (e : Expr)      -- [e]
    | star                 -- [*]  (VLA of unspecified size, prototype scope only)
    deriving Repr, BEq, Inhabited

  inductive Derived where
    | pointer (quals : List TypeQual) (attrs : List Attr)
    /-- `[static quals size]` -/
    | array (quals : List TypeQual) (isStatic : Bool) (size : ArraySize) (attrs : List Attr)
    /-- Parameter list. `void` alone is represented as `params = []` and `variadic = false`. -/
    | func (params : List ParamDecl) (variadic : Bool) (attrs : List Attr)
    /-- Phase 2: old-style (non-prototype) function declarator of C11/C17: `f()` or the K&R
        identifier list `f(a, b)`. Only produced before C23 (in C23 `f()` means `f(void)`). -/
    | funcOld (names : List String) (attrs : List Attr)
    deriving Repr, BEq, Inhabited

  structure Declarator where
    name : Option String
    loc : SrcLoc
    /-- Derivations from the identifier outward. -/
    derived : List Derived
    /-- Attributes appertaining to the declared entity (after the identifier). -/
    attrs : List Attr
    deriving Repr, BEq, Inhabited

  structure ParamDecl where
    attrs : List Attr
    specs : List DeclSpec
    decl : Declarator
    deriving Repr, BEq, Inhabited

  structure TypeName where
    specs : List DeclSpec
    /-- Abstract declarator (`name = none`). -/
    decl : Declarator
    deriving Repr, BEq, Inhabited

  inductive MemberDecl where
    /-- `specs d1 : w1, d2, ...;` Each item: optional declarator and optional bit-field width.
        An anonymous struct/union member has `items = []` and a record specifier. -/
    | field (attrs : List Attr) (specs : List DeclSpec) (items : List (Option Declarator × Option Expr)) (loc : SrcLoc)
    | staticAssert (cond : Expr) (msg : Option String) (loc : SrcLoc)
    deriving Repr, BEq, Inhabited

  structure Enumerator where
    name : String
    attrs : List Attr
    value : Option Expr
    loc : SrcLoc
    deriving Repr, BEq, Inhabited

  structure InitDeclarator where
    decl : Declarator
    init : Option Initializer
    deriving Repr, BEq, Inhabited

  inductive Decl where
    /-- `attrs specs init-declarator-list ;` (list may be empty, e.g. `struct S {..};`) -/
    | normal (attrs : List Attr) (specs : List DeclSpec) (inits : List InitDeclarator) (loc : SrcLoc)
    | staticAssert (cond : Expr) (msg : Option String) (loc : SrcLoc)
    /-- attribute-declaration `[[...]];` -/
    | attrDecl (attrs : List Attr) (loc : SrcLoc)
    deriving Repr, BEq, Inhabited

  /-- Phase 2 (GNU extended asm): one operand `[name] "constraint" (expr)`. -/
  structure AsmOperand where
    name : Option String
    constraint : String
    e : Expr
    deriving Repr, BEq, Inhabited

  /-- Phase 2 (GNU asm statement): `asm [volatile] [inline] [goto] ( template : outputs : inputs :
      clobbers : labels )`. A basic asm (`asm("nop")`) has no operands and `basic = true`. -/
  structure AsmStmt where
    template : String
    outputs : List AsmOperand := []
    inputs : List AsmOperand := []
    clobbers : List String := []
    labels : List String := []
    isVolatile : Bool := false
    isInline : Bool := false
    isGoto : Bool := false
    basic : Bool := false
    deriving Repr, BEq, Inhabited

  inductive Stmt where
    | labeled (label : String) (attrs : List Attr) (s : Stmt) (loc : SrcLoc)
    | case_ (e : Expr) (s : Stmt) (loc : SrcLoc)
    | caseRange (lo hi : Expr) (s : Stmt) (loc : SrcLoc)
    | default_ (s : Stmt) (loc : SrcLoc)
    | compound (items : List BlockItem) (loc : SrcLoc)
    /-- expression statement; `none` = null statement `;` -/
    | expr (attrs : List Attr) (e : Option Expr) (loc : SrcLoc)
    | if_ (attrs : List Attr) (c : Expr) (t : Stmt) (e : Option Stmt) (loc : SrcLoc)
    | switch_ (attrs : List Attr) (e : Expr) (body : Stmt) (loc : SrcLoc)
    | while_ (attrs : List Attr) (c : Expr) (body : Stmt) (loc : SrcLoc)
    | doWhile (attrs : List Attr) (body : Stmt) (c : Expr) (loc : SrcLoc)
    | for_ (attrs : List Attr) (init : ForInit) (cond : Option Expr) (step : Option Expr) (body : Stmt) (loc : SrcLoc)
    | goto_ (label : String) (loc : SrcLoc)
    | continue_ (loc : SrcLoc)
    | break_ (loc : SrcLoc)
    | return_ (e : Option Expr) (loc : SrcLoc)
    /-- Phase 2 (GNU): `asm` statement. -/
    | asm (a : AsmStmt) (loc : SrcLoc)
    deriving Repr, BEq, Inhabited

  inductive ForInit where
    | none
    | expr (e : Expr)
    | decl (d : Decl)
    deriving Repr, BEq, Inhabited

  inductive BlockItem where
    | decl (d : Decl)
    | stmt (s : Stmt)
    /-- C23: a label may appear before a declaration or at the end of a compound statement. -/
    | label (name : String) (attrs : List Attr) (loc : SrcLoc)
    deriving Repr, BEq, Inhabited
end

inductive ExternalDecl where
  /-- Function definition: `attrs specs declarator compound-statement`. -/
  | funcDef (attrs : List Attr) (specs : List DeclSpec) (decl : Declarator) (body : Stmt) (loc : SrcLoc)
  | decl (d : Decl)
  /-- Phase 2 (C11/C17): K&R function definition `int f(a, b) int a; char *b; { ... }` — `decl` ends
      with `Derived.funcOld names`, `krDecls` are the parameter declarations before the body. -/
  | funcDefKR (attrs : List Attr) (specs : List DeclSpec) (decl : Declarator) (krDecls : List Decl)
      (body : Stmt) (loc : SrcLoc)
  /-- Phase 2 (GNU): file-scope basic `asm("...")`. -/
  | asm (template : String) (loc : SrcLoc)
  deriving Repr, BEq, Inhabited

structure TranslationUnit where
  decls : List ExternalDecl
  deriving Repr, BEq, Inhabited

def Expr.loc : Expr → SrcLoc
  | .ident _ l | .intLit _ _ _ _ l | .floatLit _ _ l | .charLit _ _ l | .strLit _ _ l
  | .boolLit _ l | .nullptr l | .generic _ _ l | .unary _ _ l | .binary _ _ _ l | .assign _ _ _ l
  | .cond _ _ _ l | .comma _ _ l | .cast _ _ l | .sizeofExpr _ l | .sizeofType _ l | .alignofType _ l
  | .call _ _ l | .index _ _ l | .member _ _ _ l | .compoundLit _ _ _ l | .vaArg _ _ l | .offsetOf _ _ l
  | .stmtExpr _ l | .alignofExpr _ l | .typesCompatible _ _ l | .chooseExpr _ _ _ l => l

def Stmt.loc : Stmt → SrcLoc
  | .labeled _ _ _ l | .case_ _ _ l | .caseRange _ _ _ l | .default_ _ l | .compound _ l | .expr _ _ l | .if_ _ _ _ _ l
  | .switch_ _ _ _ l | .while_ _ _ _ l | .doWhile _ _ _ l | .for_ _ _ _ _ _ l | .goto_ _ l
  | .continue_ l | .break_ l | .return_ _ l | .asm _ l => l

end C23.AST

/-
  C23.Parse.Expr — expressions (§6.5, Annex A.2.1): primary (identifiers, constants, string literals,
  parenthesised, `_Generic`, `true/false/nullptr`), postfix (`[] () . -> ++ --`, compound literals),
  unary (`++ -- & * + - ~ !`, `sizeof`, `alignof`, casts), binary operators by precedence,
  conditional, assignment, comma. Builtins `__builtin_va_arg(ap, T)`, `__builtin_offsetof(T, d)`.

  OWNER: task W2-PEXPR (C23 core), extended by task PH2-GNU-EXPR (phase 2, ELEC-500) with the GNU
  expression extensions: statement expressions `({ ... })` (primary, `h.compound` for the block),
  `__alignof__ expr` / `_Alignof(expr)` / `alignof(expr)` (unary-expression operand), and
  `__builtin_types_compatible_p(T1, T2)` / `__builtin_choose_expr(c, a, b)`, parsed into the dedicated
  AST nodes `typesCompatible` / `chooseExpr` (FIX-P2-MAN21); their semantics live in Sema/GnuExpr.lean.
-/
import C23.Parse.Monad
import C23.Lex.Literal

namespace C23.Parse
open C23.AST

def binOpInfo : Punct → Option (BinaryOp × Nat)
  | .star => some (.mul, 10) | .slash => some (.div, 10) | .percent => some (.mod, 10)
  | .plus => some (.add, 9) | .minus => some (.sub, 9)
  | .shl => some (.shl, 8) | .shr => some (.shr, 8)
  | .lt => some (.lt, 7) | .gt => some (.gt, 7) | .le => some (.le, 7) | .ge => some (.ge, 7)
  | .eqeq => some (.eq, 6) | .ne => some (.ne, 6)
  | .amp => some (.bitAnd, 5) | .caret => some (.bitXor, 4) | .pipe => some (.bitOr, 3)
  | .ampamp => some (.logAnd, 2) | .pipepipe => some (.logOr, 1)
  | _ => none

/-- assignment-operator punctuators: `=` (op = none) and the compound assignments. -/
def assignOpInfo : Punct → Option (Option BinaryOp)
  | .assign => some none
  | .starAssign => some (some .mul) | .slashAssign => some (some .div) | .percentAssign => some (some .mod)
  | .plusAssign => some (some .add) | .minusAssign => some (some .sub)
  | .shlAssign => some (some .shl) | .shrAssign => some (some .shr)
  | .ampAssign => some (some .bitAnd) | .caretAssign => some (some .bitXor) | .pipeAssign => some (some .bitOr)
  | _ => none

/-- `_Generic ( assignment-expression , generic-association-list )` (§6.5.1.1). -/
partial def parseGeneric (h : Hooks) (loc : SrcLoc) : ParserM Expr := do
  expectPunct .lparen
  let ctrl ← h.assignExpr
  expectPunct .comma
  let mut assocs : List (Option TypeName × Expr) := []
  repeat
    let tn? ← if ← isKw .kwDefault then
      let _ ← advance; pure none
    else pure (some (← h.typeName))
    expectPunct .colon
    let e ← h.assignExpr
    assocs := assocs ++ [(tn?, e)]
    unless ← acceptPunct .comma do break
  expectPunct .rparen
  if assocs.isEmpty then failHere "_Generic requires at least one association"
  return .generic ctrl assocs loc

/-- `__builtin_va_arg ( assignment-expression , type-name )`. -/
partial def parseVaArg (h : Hooks) (loc : SrcLoc) : ParserM Expr := do
  let _ ← advance  -- the `__builtin_va_arg` identifier
  expectPunct .lparen
  let ap ← h.assignExpr
  expectPunct .comma
  let tn ← h.typeName
  expectPunct .rparen
  return .vaArg ap tn loc

/-- `__builtin_offsetof ( type-name , member-designator )`; the designator is `identifier
    ( . identifier | [ expression ] )*` (§7.2.1). -/
partial def parseOffsetof (h : Hooks) (loc : SrcLoc) : ParserM Expr := do
  let _ ← advance  -- the `__builtin_offsetof` identifier
  expectPunct .lparen
  let tn ← h.typeName
  expectPunct .comma
  let mut path : List Designator := [.field (← expectIdent)]
  repeat
    if ← acceptPunct .dot then path := path ++ [.field (← expectIdent)]
    else if ← acceptPunct .lbracket then
      let e ← h.expr
      expectPunct .rbracket
      path := path ++ [.index e]
    else break
  expectPunct .rparen
  return .offsetOf tn path loc

/-- GNU statement expression `( { block-items } )`: the block is parsed with the `h.compound` hook
    (so declarations, labels and nested statements all work); its items become
    `AST.Expr.stmtExpr`. -/
partial def parseStmtExpr (h : Hooks) (loc : SrcLoc) : ParserM Expr := do
  let st ← h.compound
  let items := match st with | .compound is _ => is | _ => []
  expectPunct .rparen
  return .stmtExpr items loc

/-- `__builtin_types_compatible_p ( type-name , type-name )` → `AST.Expr.typesCompatible`
    (semantics: `Sema.checkTypesCompatible` in Sema/GnuExpr.lean). -/
partial def parseTypesCompatibleP (h : Hooks) (loc : SrcLoc) : ParserM Expr := do
  let _ ← advance  -- the `__builtin_types_compatible_p` identifier
  expectPunct .lparen
  let t1 ← h.typeName
  expectPunct .comma
  let t2 ← h.typeName
  expectPunct .rparen
  return .typesCompatible t1 t2 loc

/-- `__builtin_choose_expr ( const, e1, e2 )` → `AST.Expr.chooseExpr`
    (semantics: `Sema.checkChooseExpr` in Sema/GnuExpr.lean). -/
partial def parseChooseExpr (h : Hooks) (loc : SrcLoc) : ParserM Expr := do
  let _ ← advance  -- the `__builtin_choose_expr` identifier
  expectPunct .lparen
  let c ← h.assignExpr
  expectPunct .comma
  let a ← h.assignExpr
  expectPunct .comma
  let b ← h.assignExpr
  expectPunct .rparen
  return .chooseExpr c a b loc

/-- Count the characters of a plain character constant's body (between the quotes):
    each escape sequence (`\x…`, `\u…`, `\U…`, an octal escape, `\` + any other
    character) counts as one character, every other byte as one. `none` for a
    malformed body (the lexer already diagnosed that). -/
private partial def charConstUnits (body : String) : Option Nat :=
  let isHex (c : Char) := c.isDigit || ('a' ≤ c && c ≤ 'f') || ('A' ≤ c && c ≤ 'F')
  let rec go (s : String) (acc : Nat) : Option Nat :=
    if s.isEmpty then some acc
    else if s.get 0 == '\\' then
      let rest := s.drop 1
      if rest.isEmpty then none
      else
        let c := rest.get 0
        if c == 'x' then
          let hex := (rest.drop 1).takeWhile isHex
          if hex.isEmpty then none else go ((rest.drop 1).drop hex.length) (acc + 1)
        else if c == 'u' then
          let hex := (rest.drop 1).takeWhile isHex
          go ((rest.drop 1).drop (min hex.length 4)) (acc + 1)
        else if c == 'U' then
          let hex := (rest.drop 1).takeWhile isHex
          go (rest.drop 1 |> fun r => r.drop (min hex.length 8)) (acc + 1)
        else if c.isDigit then
          -- octal escape: up to three octal digits
          let oct := rest.takeWhile (·.isDigit)
          go (rest.drop (min oct.length 3)) (acc + 1)
        else go (rest.drop 1) (acc + 1)
    else go (s.drop 1) (acc + 1)
  go body 0

/-- -Wmultichar: a plain multi-character character constant (`'ab'`), diagnosed by
    default. Escape sequences count as one character each, so `'\n'`, `'\x41'`,
    `'\101'`, `'\\'`, `'\''` and `'A'` are single-character constants. -/
private def warnMultichar (spelling : String) (loc : SrcLoc) : ParserM Unit := do
  if 2 ≤ spelling.length && spelling.startsWith "'" && spelling.endsWith "'" then
    let body := (spelling.drop 1).dropRight 1
    match charConstUnits body with
    | some n => if n > 1 then warnAt "multichar" loc "multi-character character constant"
    | none => pure ()

/-! ### GNU imaginary constants (complex extension, task PH3-GNUCPLX) -/

/-- Is a floating-constant token spelling an imaginary constant (`i`/`I`/`j`/`J` marker,
    optionally before an `f`/`l` suffix in either order)? The lexer strips the marker from
    the value, so the parser recovers it from the raw spelling with the same helper the
    lexer uses. -/
private def ImagConst.isImagSpelling (s : String) : Bool :=
  (C23.Lex.stripImagSuffix s).isSome

/-- The complex type of an imaginary constant: `2.0i` is `double _Complex`, `1.5fi` is
    `float _Complex`, `2.0Lj` is `long double _Complex` (GCC). Decimal floating constants
    have no imaginary form. -/
private def ImagConst.specs (s : FloatSuffix) : Option (List DeclSpec) :=
  match s with
  | .none => some [.typeSpec .double, .typeSpec .complex]
  | .f => some [.typeSpec .float, .typeSpec .complex]
  | .l => some [.typeSpec .long, .typeSpec .double, .typeSpec .complex]
  | _ => none

/-- Is the current token one of the GNU complex part operators `__real__` / `__imag__`
    (or their short spellings)? Reserved identifiers, recognised everywhere as in GCC. -/
private def isGnuPartOp : ParserM Bool := do
  match (← peek).kind with
  | .ident n => return n == "__real__" || n == "__real" || n == "__imag__" || n == "__imag"
  | _ => return false

/-- An imaginary constant parses as the real floating constant cast to its complex type.
    The synthesized abstract declarator carries the reserved marker name
    `__imaginary__` (user-written casts are abstract and never have a name), which tells
    Sema to build the *purely imaginary* constant instead of a real-to-complex cast. -/
private def imagConst (specs : List DeclSpec) (f : FloatConst) (s : FloatSuffix) (loc : SrcLoc) :
    Expr :=
  .cast { specs := specs, decl := { name := some "__imaginary__", loc := loc, derived := [], attrs := [] } }
    (.floatLit f s loc) loc

mutual
partial def parsePrimary (h : Hooks) : ParserM Expr := do
  let t ← peek
  match t.kind with
  | .ident n =>
      if n == "__builtin_va_arg" && (← isPunctAt 1 .lparen) then parseVaArg h t.loc
      else if n == "__builtin_offsetof" && (← isPunctAt 1 .lparen) then parseOffsetof h t.loc
      else if n == "__builtin_types_compatible_p" && (← isPunctAt 1 .lparen) then parseTypesCompatibleP h t.loc
      else if n == "__builtin_choose_expr" && (← isPunctAt 1 .lparen) then parseChooseExpr h t.loc
      else let _ ← advance; return .ident n t.loc
  | .intLit v d u s => let _ ← advance; return .intLit v d u s t.loc
  | .floatLit f s =>
      let _ ← advance
      -- GNU imaginary constant (`2.0i`): the lexer strips the imaginary suffix from the
      -- value; recover it from the spelling and cast the real constant to the complex type
      -- (§6.4.4.2 + GNU extension: `2.0i` is `double _Complex`, `1.5fi` is `float _Complex`,
      -- `2.0Lj` is `long double _Complex`).
      if ImagConst.isImagSpelling t.spelling then
        match ImagConst.specs s with
        | some specs => return imagConst specs f s t.loc
        | none => failHere "imaginary constants of decimal floating type are not supported"
      else
        return .floatLit f s t.loc
  | .charLit e v =>
      let _ ← advance
      if e == .plain then warnMultichar t.spelling t.loc
      return .charLit e v t.loc
  | .strLit e us => let _ ← advance; return .strLit e us t.loc
  | .kw .kwTrue => let _ ← advance; return .boolLit true t.loc
  | .kw .kwFalse => let _ ← advance; return .boolLit false t.loc
  | .kw .kwNullptr => let _ ← advance; return .nullptr t.loc
  | .kw .kwGeneric => let _ ← advance; parseGeneric h t.loc
  | .punct .lparen =>
    -- `( type-name )` cast / compound literal, or a parenthesised expression. C23 compound
    -- literals may carry storage-class-specifiers before the type-name: `( static T ) { ... }`.
    -- Only the `(` (and, if present, storage-class-specifiers) is consumed before the decision,
    -- so the parenthesised-expression path continues from inside the parentheses.
    let _ ← advance
    let mut storage : List StorageClass := []
    repeat
      let k? ← match (← peek).kind with
        | .kw .kwStatic => pure (some StorageClass.static)
        | .kw .kwExtern => pure (some StorageClass.extern)
        | .kw .kwRegister => pure (some StorageClass.register)
        | .kw .kwThreadLocal => pure (some StorageClass.threadLocal)
        | .kw .kwConstexpr => pure (some StorageClass.constexpr)
        | .kw .kwAuto => pure (some StorageClass.auto)
        | _ => pure none
      match k? with
      | some k => let _ ← advance; storage := storage ++ [k]
      | none => break
    if ← h.startsTypeName then
      let tn ← h.typeName
      expectPunct .rparen
      if ← isPunct .lbrace then
        let init ← h.initializer
        return .compoundLit storage tn init t.loc
      else
        unless storage.isEmpty do failHere "storage-class-specifier requires a compound literal"
        return .cast tn (← parseCastExpr h) t.loc
    else
      unless storage.isEmpty do failHere "expected type-name after storage-class-specifier"
      -- GNU statement expression `({ block-items })`: a brace group inside parentheses can only
      -- be a statement expression (a compound literal needs a type-name first).
      if ← isPunct .lbrace then
        unless (← getOpts).gnu do
          pedanticAt t.loc "ISO C forbids braced-groups within expressions"
        return ← parseStmtExpr h t.loc
      let e ← h.expr
      expectPunct .rparen
      return e
  | _ => failHere "expected expression"

partial def parsePostfixOps (h : Hooks) (e : Expr) : ParserM Expr := do
  let mut e := e
  repeat
    let loc ← curLoc
    if ← acceptPunct .lbracket then
      let i ← h.expr
      expectPunct .rbracket
      e := .index e i loc
    else if ← acceptPunct .lparen then
      let mut args : List Expr := []
      unless ← isPunct .rparen do
        args := args ++ [← h.assignExpr]
        while ← acceptPunct .comma do args := args ++ [← h.assignExpr]
      expectPunct .rparen
      e := .call e args loc
    else if ← acceptPunct .dot then
      e := .member e (← expectIdent) false loc
    else if ← acceptPunct .arrow then
      e := .member e (← expectIdent) true loc
    else if ← acceptPunct .plusplus then
      e := .unary .postInc e loc
    else if ← acceptPunct .minusminus then
      e := .unary .postDec e loc
    else break
  return e

/-- cast-expression (§6.5.5): unary-expression or `( type-name ) cast-expression`.
    The `( type-name )` prefix is recognised inside `parsePrimary` (which consumes the `(` and
    the type-name), so here we only need the operand side plus the unary operators. -/
partial def parseCastExpr (h : Hooks) : ParserM Expr := parseUnary h

partial def parseUnary (h : Hooks) : ParserM Expr := do
  let loc ← curLoc
  if ← acceptPunct .plusplus then return .unary .preInc (← parseUnary h) loc
  else if ← acceptPunct .minusminus then return .unary .preDec (← parseUnary h) loc
  else if ← acceptPunct .amp then return .unary .addrOf (← parseUnary h) loc
  else if ← acceptPunct .star then return .unary .deref (← parseUnary h) loc
  else if ← acceptPunct .plus then return .unary .plus (← parseUnary h) loc
  else if ← acceptPunct .minus then return .unary .neg (← parseUnary h) loc
  else if ← acceptPunct .tilde then return .unary .bitNot (← parseUnary h) loc
  else if ← acceptPunct .bang then return .unary .logNot (← parseUnary h) loc
  else if ← isKw .kwSizeof then
    let _ ← advance
    let m ← mark
    if ← acceptPunct .lparen then
      if ← h.startsTypeName then
        let tn ← h.typeName
        expectPunct .rparen
        return .sizeofType tn loc
      else reset m
    return .sizeofExpr (← parseUnary h) loc
  else if ← isKw .kwAlignof then
    let kw ← peek
    let _ ← advance
    -- `alignof ( type-name )` (§6.5.3.4); GNU: `__alignof__ expr`, `_Alignof(expr)`,
    -- `__alignof__ ( type-name )` — an operand that is not a type-name is an expression.
    if ← acceptPunct .lparen then
      if ← h.startsTypeName then
        let tn ← h.typeName
        expectPunct .rparen
        return .alignofType tn loc
      else
        -- GNU extension: alignment of the expression's type (or of the named object)
        let e ← h.expr
        expectPunct .rparen
        return .alignofExpr e loc
    else
      -- GNU extension: `__alignof__ expr` without parentheses
      unless (← getOpts).gnu do
        pedanticAt kw.loc "ISO C requires parentheses around the alignof operand"
      let e ← parseUnary h
      return .alignofExpr e loc
  else if ← isGnuPartOp then
    -- GNU `__real__` / `__imag__` (complex extension): reserved identifiers used as prefix
    -- operators on a unary-expression, like `sizeof`. Parsed as a member access with the
    -- reserved spelling; the semantics live in Sema (checkMember).
    let name := match (← peek).kind with | .ident n => n | _ => "__real__"
    let _ ← advance
    return .member (← parseUnary h) name false loc
  else parsePostfixOps h (← parsePrimary h)
end

/-- Precedence climbing over binary operators with precedence ≥ `minPrec`. -/
partial def parseBinary (h : Hooks) (minPrec : Nat) : ParserM Expr := do
  let mut lhs ← parseUnary h
  repeat
    let t ← peek
    match t.kind with
    | .punct p =>
      match binOpInfo p with
      | some (op, prec) =>
        if prec < minPrec then break
        let _ ← advance
        let rhs ← parseBinary h (prec + 1)
        lhs := .binary op lhs rhs t.loc
      | none => break
    | _ => break
  return lhs

/-- conditional-expression (§6.5.15): `logical-OR ? expression : conditional-expression`. -/
partial def parseCondExpr (h : Hooks) : ParserM Expr := do
  let c ← parseBinary h 1
  let loc ← curLoc
  if ← acceptPunct .question then
    let t ← h.expr
    expectPunct .colon
    let e ← parseCondExpr h
    return .cond c t e loc
  else return c

/-- assignment-expression (§6.5.17) -/
partial def parseAssignExpr (h : Hooks) : ParserM Expr := do
  let lhs ← parseCondExpr h
  let t ← peek
  match t.kind with
  | .punct p =>
    match assignOpInfo p with
    | some op =>
      let _ ← advance
      return .assign op lhs (← parseAssignExpr h) t.loc
    | none => return lhs
  | _ => return lhs

/-- expression (comma) -/
partial def parseExpr (h : Hooks) : ParserM Expr := do
  let mut e ← parseAssignExpr h
  repeat
    let loc ← curLoc
    if ← acceptPunct .comma then e := .comma e (← parseAssignExpr h) loc
    else break
  return e

end C23.Parse

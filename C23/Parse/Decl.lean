/-
  C23.Parse.Decl — declarations (§6.7, Annex A.2.2): declaration specifiers (storage classes,
  type specifiers incl. `_BitInt(N)`, `typeof`, `typeof_unqual`, `_Atomic(T)`, struct/union/enum
  specifiers with C23 fixed underlying enum types, typedef names), qualifiers, function specifiers,
  `alignas`, attribute specifier sequences `[[...]]`, declarators and abstract declarators,
  parameter lists, type names, initializers with designators, `static_assert`, attribute declarations.
  Maintains typedef-name scopes (Parse.Monad.declareName).

  OWNER: task W2-PDECL.
-/
import C23.Parse.Monad

namespace C23.Parse
open C23.AST

/-- `asm`, `__asm__`, or `__asm` at the current position. The GNU spellings lex as identifiers
    (they are not keywords), so they are recognized here; the caller consumes the token. -/
def atAsmKw : ParserM Bool := do
  if ← isKw .kwAsm then return true
  else match (← peek).kind with
    | .ident n => return n == "__asm__" || n == "__asm"
    | _ => return false

/-! ### Attribute specifier sequences (§6.7.13) -/

/-- Collect the balanced token sequence between the parentheses of an attribute argument clause.
    Stops before the matching `)` (depth 0), which the caller consumes. -/
private partial def balancedAttrTokens : ParserM (Array Token) := do
  let mut out : Array Token := #[]
  let mut depth : Nat := 0
  repeat
    let t ← peek
    match t.kind with
    | .eof => failHere "unbalanced tokens in attribute"
    | .punct .lparen | .punct .lbracket | .punct .lbrace =>
      depth := depth + 1
      out := out.push (← advance)
    | .punct .rparen | .punct .rbracket | .punct .rbrace =>
      if depth == 0 then break
      depth := depth - 1
      out := out.push (← advance)
    | _ => out := out.push (← advance)
  return out

/-- One attribute: `ident`, `ident::ident`, each optionally with `( balanced-tokens )`. -/
private def parseOneAttr : ParserM Attr := do
  let loc ← curLoc
  let first ← expectIdent
  if ← acceptPunct .coloncolon then
    let second ← expectIdent
    if ← acceptPunct .lparen then
      let args ← balancedAttrTokens
      expectPunct .rparen
      return { ns := some first, name := second, args := some args, loc := loc }
    return { ns := some first, name := second, loc := loc }
  else
    if ← acceptPunct .lparen then
      let args ← balancedAttrTokens
      expectPunct .rparen
      return { name := first, args := some args, loc := loc }
    return { name := first, loc := loc }

/-- Is the current token the GNU attribute specifier `__attribute__` / `__attribute`? -/
private def atGnuAttribute : ParserM Bool := do
  match (← peek).kind with
  | .ident n => pure (n == "__attribute__" || n == "__attribute")
  | _ => pure false

/-- Strip the GNU `__` decoration from an attribute name (`__noreturn__` → `noreturn`). -/
def stripGnuName (n : String) : String :=
  let s := if n.startsWith "__" then n.drop 2 else n
  if s.endsWith "__" then s.dropRight 2 else s

/-- One GNU attribute: `name` or `name ( balanced-tokens )`. The name may be an identifier or a
    keyword (`noreturn`, `__unused__`, `const`, `volatile`, `inline`, ...); the argument clause is
    kept as the raw token sequence. -/
private def parseGnuAttr : ParserM Attr := do
  let loc ← curLoc
  let t ← advance
  let raw ← match t.kind with
    | .ident n => pure n
    | .kw k => pure k.spelling
    | _ => pure "?"
  let args ←
    if ← acceptPunct .lparen then
      let ts ← balancedAttrTokens
      expectPunct .rparen
      pure (some ts)
    else pure none
  return { ns := some "gnu", name := stripGnuName raw, args := args, loc := loc }

/-- `pedanticAt`, but at most once per (loc, msg): used on paths that can be parsed twice
    (speculative parsing before a reset-and-reparse would otherwise duplicate the diagnostic). -/
def pedanticOnce (loc : SrcLoc) (msg : String) : ParserM Unit := do
  let s ← get
  unless s.diags.any (fun d => d.loc == loc && d.msg == msg) do
    pedanticAt loc msg

/-- Consume `__attribute__` (the leading identifier is still unconsumed) and return the GNU
    attributes. The standard GNU spelling wraps the list in a second pair of parentheses,
    `__attribute__((...))`; the single-parenthesis `__attribute (...)` spelling is accepted too. -/
private partial def parseGnuAttrClause : ParserM (List Attr) := do
  let _ ← advance
  expectPunct .lparen
  let double ← acceptPunct .lparen
  let attrs ←
    if ← isPunct .rparen then pure []
    else
      let rec loop (acc : List Attr) : ParserM (List Attr) := do
        let a ← parseGnuAttr
        let acc := acc ++ [a]
        if ← acceptPunct .comma then loop acc else pure acc
      loop []
  if double then expectPunct .rparen
  expectPunct .rparen
  return attrs

/-- Parse a possibly empty attribute-specifier-sequence, plus the GNU spellings
    `__attribute__((...))` / `__attribute((...))`, which are kept as attributes with namespace
    "gnu" (names stripped of their `__` decoration, arguments as raw tokens). The C23-only
    diagnostic is emitted through `pedanticOnce`, so a speculative scan-ahead probe followed by
    a reset-and-reparse does not duplicate it. -/
partial def parseAttributes (_h : Hooks) : ParserM (List Attr) := do
  let mut out : List Attr := []
  repeat
    if (← isPunct .lbracket) && (← isPunctAt 1 .lbracket) then
      if (← getOpts).preC23 then
        pedanticOnce (← curLoc) "ISO C does not support '[[]]' attributes before C23"
      let _ ← advance
      let _ ← advance
      unless ← isPunct .rbracket do
        repeat
          out := out ++ [← parseOneAttr]
          unless ← acceptPunct .comma do break
      expectPunct .rbracket
      expectPunct .rbracket
    else if ← atGnuAttribute then
      let as ← parseGnuAttrClause
      out := out ++ as
    else break
  return out

/-! ### Disambiguation helpers -/

/-- GNU spellings of `typeof` lex as identifiers, not keywords. -/
def isGnuTypeof (n : String) : Bool :=
  n == "__typeof__" || n == "__typeof" || n == "__typeof_unqual__" || n == "__typeof_unqual"

/-- Keywords that can begin declaration specifiers (§6.7.1–6.7.5). `static_assert` is included
    because a block item beginning with it is a declaration, not an expression statement. -/
private def kwStartsSpec (k : Keyword) : Bool :=
  match k with
  | .kwVoid | .kwChar | .kwShort | .kwInt | .kwLong | .kwFloat | .kwDouble | .kwSigned
  | .kwUnsigned | .kwBool | .kwComplex | .kwDecimal32 | .kwDecimal64 | .kwDecimal128
  | .kwBitInt | .kwAtomic | .kwTypeof | .kwTypeofUnqual | .kwStruct | .kwUnion | .kwEnum
  | .kwConst | .kwVolatile | .kwRestrict
  | .kwTypedef | .kwExtern | .kwStatic | .kwAuto | .kwRegister | .kwConstexpr | .kwThreadLocal
  | .kwInline | .kwNoreturn | .kwAlignas | .kwStaticAssert => true
  | _ => false

/-- Does the token after `(` begin a parameter list (as opposed to a parenthesized declarator)?
    A parameter starts with declaration specifiers; a parenthesized declarator starts with
    `*`, `(`, or a non-typedef identifier. -/
private def atParamList : ParserM Bool := do
  match (← peek).kind with
  | .punct .rparen => return true
  | .punct .ellipsis => return true
  | .kw k => return kwStartsSpec k
  | .ident n => return isGnuTypeof n || (← isTypedefName n)
  | _ => return false

/-- Does the current token begin a type-name / declaration specifier sequence? Also true for a
    leading `[[...]]` followed by such a token (attributes on a declaration), checked by scanning
    ahead and resetting the position. -/
partial def startsTypeName (h : Hooks) : ParserM Bool := do
  match (← peek).kind with
  | .kw k => return kwStartsSpec k
  | .ident n =>
    if n == "__attribute__" || n == "__attribute" then
      -- `__attribute__((...)) type ...` is a declaration; scan ahead past the clause
      let p ← mark
      let _ ← parseGnuAttrClause
      let b ← startsTypeName h
      reset p
      return b
    else if n == "typeof" || n == "typeof_unqual" then
      -- C23 `typeof` lexes as an identifier before C23 (where it is a keyword); it
      -- begins a declaration-specifier-sequence in every dialect
      return (← isPunctAt 1 .lparen) || (← isTypedefName n)
    else return isGnuTypeof n || (← isTypedefName n)
  | .punct .lbracket =>
    -- `[[...]] type ...` is a declaration; `[[...]] expr` is a statement. Scan ahead.
    -- A single `[` never begins a type name.
    if ← isPunctAt 1 .lbracket then
      let p ← mark
      let _ ← parseAttributes h
      let b ← startsTypeName h
      reset p
      return b
    else return false
  | _ => return false

/-! ### Declaration specifiers -/

mutual

/-- The argument of a `typeof`/`typeof_unqual` (or GNU `__typeof__`/`__typeof`/`__typeof_unqual__`)
    specifier: a type-name or an expression, followed by `)`. The keyword and `(` are already
    consumed. -/
private partial def parseTypeofArg (h : Hooks) (unqual : Bool) : ParserM DeclSpec := do
  if ← startsTypeName h then
    let tn ← parseTypeName h
    expectPunct .rparen
    return .typeSpec (.typeofType tn unqual)
  else
    let e ← h.assignExpr
    expectPunct .rparen
    return .typeSpec (.typeofExpr e unqual)

/-- Parse a struct/union specifier (§6.7.2.1–6.7.2.2). The keyword is already consumed. -/
private partial def parseRecordSpec (h : Hooks) (isUnion : Bool) (loc : SrcLoc) : ParserM TypeSpec := do
  let attrs ← parseAttributes h
  let tag ← match (← peek).kind with
    | .ident n => let _ ← advance; pure (some n)
    | _ => pure none
  if ← isPunct .lbrace then
    let _ ← advance
    let members ← parseStructDecls h
    expectPunct .rbrace
    return .record isUnion attrs tag (some members) loc
  else
    if tag.isNone then failHere "expected identifier or '{' after 'struct'/'union'"
    return .record isUnion attrs tag none loc

/-- struct-declaration-list: member declarations, anonymous members, bit-fields, static_asserts. -/
private partial def parseStructDecls (h : Hooks) : ParserM (List MemberDecl) := do
  let mut out : List MemberDecl := []
  while !(← isPunct .rbrace) do
    if ← isEof then failHere "expected '}'"
    if ← isKw .kwStaticAssert then
      let loc ← curLoc
      let _ ← advance
      let (c, msg) ← parseStaticAssertTail h
      out := out ++ [.staticAssert c msg loc]
    else
      let loc ← curLoc
      let attrs ← parseAttributes h
      let specs ← parseDeclSpecs h
      if ← acceptPunct .semi then
        -- anonymous struct/union member (specifier only)
        out := out ++ [.field attrs specs [] loc]
      else
        let mut items : List (Option Declarator × Option Expr) := []
        repeat
          if ← isPunct .colon then
            -- unnamed bit-field `int : 3;`
            let _ ← advance
            items := items ++ [(none, some (← h.condExpr))]
          else
            let d ← parseDeclarator h false
            let w ← if ← acceptPunct .colon then pure (some (← h.condExpr)) else pure none
            items := items ++ [(some d, w)]
          unless ← acceptPunct .comma do break
        expectPunct .semi
        out := out ++ [.field attrs specs items loc]
  return out

/-- enum-specifier (§6.7.2.3) with optional C23 fixed underlying type. Keyword already consumed. -/
private partial def parseEnumSpec (h : Hooks) (loc : SrcLoc) : ParserM TypeSpec := do
  let attrs ← parseAttributes h
  let tag ← match (← peek).kind with
    | .ident n => let _ ← advance; pure (some n)
    | _ => pure none
  let underlying ←
    if ← acceptPunct .colon then do
      if (← getOpts).preC23 then
        pedanticOnce loc "ISO C does not support 'enum' with a fixed underlying type before C23"
      pure (some (← parseTypeName h))
    else
      pure none
  let enums ← if ← isPunct .lbrace then
    let _ ← advance
    let mut es : List Enumerator := []
    while !(← isPunct .rbrace) do
      if ← isEof then failHere "expected '}'"
      let eloc ← curLoc
      let n ← expectIdent
      let eattrs ← parseAttributes h
      let v ← if ← acceptPunct .assign then pure (some (← h.condExpr)) else pure none
      es := es ++ [{ name := n, attrs := eattrs, value := v, loc := eloc }]
      unless ← acceptPunct .comma do break
    expectPunct .rbrace
    -- enumerators are ordinary identifiers in the enclosing scope
    for e in es do declareName e.name false
    pure (some es)
  else
    if tag.isNone then failHere "expected identifier or '{' after 'enum'"
    pure none
  return .enum attrs tag underlying enums loc

/-- declaration-specifiers (§6.7.1): storage classes, function specifiers, qualifiers,
    `alignas`, attribute sequences and type specifiers, in source order. -/
partial def parseDeclSpecs (h : Hooks) : ParserM (List DeclSpec) := do
  let mut specs : List DeclSpec := []
  repeat
    let t ← peek
    match t.kind with
    | .punct .lbracket =>
      -- attribute-specifier-sequence among the specifiers (appertains to the type);
      -- a single `[` is an array declarator suffix, not an attribute
      if ← isPunctAt 1 .lbracket then
        let attrs ← parseAttributes h
        unless attrs.isEmpty do specs := specs ++ [.attrs attrs]
      else break
    | .kw k =>
      match k with
      | .kwInt => let _ ← advance; specs := specs ++ [.typeSpec .int]
      | .kwVoid => let _ ← advance; specs := specs ++ [.typeSpec .void]
      | .kwChar => let _ ← advance; specs := specs ++ [.typeSpec .char]
      | .kwShort => let _ ← advance; specs := specs ++ [.typeSpec .short]
      | .kwLong => let _ ← advance; specs := specs ++ [.typeSpec .long]
      | .kwFloat => let _ ← advance; specs := specs ++ [.typeSpec .float]
      | .kwDouble => let _ ← advance; specs := specs ++ [.typeSpec .double]
      | .kwSigned => let _ ← advance; specs := specs ++ [.typeSpec .signed]
      | .kwUnsigned => let _ ← advance; specs := specs ++ [.typeSpec .unsigned]
      | .kwBool => let _ ← advance; specs := specs ++ [.typeSpec .bool]
      | .kwComplex => let _ ← advance; specs := specs ++ [.typeSpec .complex]
      | .kwDecimal32 => let _ ← advance; specs := specs ++ [.typeSpec .decimal32]
      | .kwDecimal64 => let _ ← advance; specs := specs ++ [.typeSpec .decimal64]
      | .kwDecimal128 => let _ ← advance; specs := specs ++ [.typeSpec .decimal128]
      | .kwConst => let _ ← advance; specs := specs ++ [.qual .const]
      | .kwVolatile => let _ ← advance; specs := specs ++ [.qual .volatile]
      | .kwRestrict => let _ ← advance; specs := specs ++ [.qual .restrict]
      | .kwAtomic =>
        if ← isPunctAt 1 .lparen then
          -- `_Atomic ( type-name )`
          let _ ← advance
          let _ ← advance
          let tn ← parseTypeName h
          expectPunct .rparen
          specs := specs ++ [.typeSpec (.atomic tn)]
        else
          let _ ← advance
          specs := specs ++ [.qual .atomic]
      | .kwStruct =>
        let _ ← advance
        specs := specs ++ [.typeSpec (← parseRecordSpec h false t.loc)]
      | .kwUnion =>
        let _ ← advance
        specs := specs ++ [.typeSpec (← parseRecordSpec h true t.loc)]
      | .kwEnum =>
        let _ ← advance
        specs := specs ++ [.typeSpec (← parseEnumSpec h t.loc)]
      | .kwBitInt =>
        let _ ← advance
        expectPunct .lparen
        let e ← h.condExpr
        expectPunct .rparen
        specs := specs ++ [.typeSpec (.bitInt e)]
      | .kwTypeof | .kwTypeofUnqual =>
        -- accepted in every dialect, with a pedantic diagnostic in strict ISO mode before C23
        if (← getOpts).preC23 && !(← getOpts).gnu then
          pedanticOnce (← curLoc) s!"ISO C does not support '{Keyword.spelling k}' before C23"
        let unqual := k == .kwTypeofUnqual
        let _ ← advance
        expectPunct .lparen
        specs := specs ++ [← parseTypeofArg h unqual]
      | .kwAlignas =>
        let _ ← advance
        expectPunct .lparen
        if ← startsTypeName h then
          let tn ← parseTypeName h
          expectPunct .rparen
          specs := specs ++ [.align (.type tn)]
        else
          let e ← h.condExpr
          expectPunct .rparen
          specs := specs ++ [.align (.expr e)]
      | .kwTypedef => let _ ← advance; specs := specs ++ [.storage .typedef]
      | .kwExtern => let _ ← advance; specs := specs ++ [.storage .extern]
      | .kwStatic => let _ ← advance; specs := specs ++ [.storage .static]
      | .kwAuto => let _ ← advance; specs := specs ++ [.storage .auto]
      | .kwRegister => let _ ← advance; specs := specs ++ [.storage .register]
      | .kwConstexpr => let _ ← advance; specs := specs ++ [.storage .constexpr]
      | .kwThreadLocal => let _ ← advance; specs := specs ++ [.storage .threadLocal]
      | .kwInline => let _ ← advance; specs := specs ++ [.funcSpec .inline]
      | .kwNoreturn => let _ ← advance; specs := specs ++ [.funcSpec .noreturn]
      | .kwStaticAssert =>
        -- `static_assert` is a declaration of its own, handled by `parseDeclaration`.
        -- `Parse.Stmt.parseExternalDecl` probes `parseDeclSpecs` + `parseDeclarator` before
        -- delegating to `parseDeclaration`; return a placeholder without consuming so the probe
        -- succeeds and the real parse happens in `parseDeclaration`.
        if specs.isEmpty then return [.attrs []] else break
      | _ => break
    | .ident n =>
      -- GNU spellings of typeof lex as identifiers (they are not C23 keywords)
      if n == "__attribute__" || n == "__attribute" then
        -- GNU attribute clause among the declaration specifiers: parse and discard
        let as ← parseGnuAttrClause
        unless as.isEmpty do specs := specs ++ [.attrs as]
      else if n == "__typeof__" || n == "__typeof" then
        let _ ← advance
        expectPunct .lparen
        specs := specs ++ [← parseTypeofArg h false]
      else if isGnuTypeof n then
        let _ ← advance
        expectPunct .lparen
        specs := specs ++ [← parseTypeofArg h true]
      else if (n == "typeof" || n == "typeof_unqual") && (← isPunctAt 1 .lparen) then
        -- C23 `typeof` lexes as an identifier before C23 (where it is a keyword); accepted in
        -- every dialect, with a pedantic diagnostic in strict ISO mode
        if (← getOpts).preC23 && !(← getOpts).gnu then
          pedanticOnce (← curLoc) s!"ISO C does not support '{n}' before C23"
        let _ ← advance
        expectPunct .lparen
        specs := specs ++ [← parseTypeofArg h (n == "typeof_unqual")]
      else
        -- a typedef name is a type specifier only if no other type specifier came before (§6.7.8)
        let hasType := specs.any (fun s => s matches .typeSpec _)
        if !hasType then
          if n == "__builtin_va_list" then
            let _ ← advance
            specs := specs ++ [.typeSpec .vaList]
          else if ← isTypedefName n then
            let _ ← advance
            specs := specs ++ [.typeSpec (.typedefName n t.loc)]
          else break
        else break
    | _ => break
  if specs.isEmpty then failHere "expected declaration specifiers"
  return specs

-- Declarators (§6.7.7)

/-- `[ attribute-seq? qualifiers? static? expr? ]` array suffix. The `[` is still unconsumed. -/
private partial def parseArraySuffix (h : Hooks) : ParserM Derived := do
  let _ ← advance
  let mut quals : List TypeQual := []
  let mut isStatic := false
  repeat
    if ← isKw .kwStatic then let _ ← advance; isStatic := true
    else if ← isKw .kwConst then let _ ← advance; quals := quals ++ [.const]
    else if ← isKw .kwVolatile then let _ ← advance; quals := quals ++ [.volatile]
    else if ← isKw .kwRestrict then let _ ← advance; quals := quals ++ [.restrict]
    else if ← isKw .kwAtomic then let _ ← advance; quals := quals ++ [.atomic]
    else break
  let size : ArraySize ←
    if ← isPunct .rbracket then pure .none
    else if (← isPunct .star) && (← isPunctAt 1 .rbracket) then
      let _ ← advance
      pure .star
    else pure (.expr (← h.assignExpr))
  expectPunct .rbracket
  return .array quals isStatic size []

/-- `( parameter-list )` function suffix. The `(` is still unconsumed. -/
private partial def parseFuncSuffix (h : Hooks) (allowAbstract : Bool) : ParserM Derived := do
  let _ ← advance
  -- C11/C17 old-style declarators: `f()` and the K&R identifier list `f(a, b)` (only where a
  -- declarator name is possible; abstract declarators keep the prototype form)
  if !allowAbstract && (← getOpts).preC23 then
    if ← isPunct .rparen then
      let _ ← advance
      return .funcOld [] []
    else if !(← atParamList) then
      let mut names : List String := []
      repeat
        names := names ++ [← expectIdent]
        unless ← acceptPunct .comma do break
      expectPunct .rparen
      return .funcOld names []
  let mut params : List ParamDecl := []
  let mut variadic := false
  unless ← isPunct .rparen do
    if (← isKw .kwVoid) && (← isPunctAt 1 .rparen) then
      let _ ← advance
    else
      repeat
        if ← isPunct .ellipsis then
          let _ ← advance
          variadic := true
          break
        let pattrs ← parseAttributes h
        let specs ← parseDeclSpecs h
        -- C23 removed the identifier list: every parameter needs declaration specifiers
        if specs.isEmpty then failHere "expected declaration specifiers in parameter list"
        let d ← parseDeclarator h true
        params := params ++ [{ attrs := pattrs, specs := specs, decl := d }]
        unless ← acceptPunct .comma do break
  expectPunct .rparen
  return .func params variadic []

/--
Parse a (possibly abstract) declarator. Derivations are recorded from the identifier outward:
`derived = base ++ suffixes ++ prefix-pointers`, where `base` comes from a parenthesized inner
declarator, `suffixes` are the array/function suffixes, and the prefix `*` pointers (leftmost =
outermost) wrap everything.
-/
partial def parseDeclarator (h : Hooks) (allowAbstract : Bool) : ParserM Declarator := do
  let loc ← curLoc
  -- attributes before the declarator (`int (__attribute__((noreturn)) *fp)(void);`,
  -- `int x, __attribute__((unused)) y;`): they appertain to the declared entity
  let leadAttrs ← parseAttributes h
  -- prefix pointers: `* attribute-seq? qualifier-list?` repeated
  let mut ptrs : List (List TypeQual × List Attr) := []
  while ← isPunct .star do
    let _ ← advance
    let pattrs ← parseAttributes h
    let mut qs : List TypeQual := []
    repeat
      if ← isKw .kwConst then let _ ← advance; qs := qs ++ [.const]
      else if ← isKw .kwVolatile then let _ ← advance; qs := qs ++ [.volatile]
      else if ← isKw .kwRestrict then let _ ← advance; qs := qs ++ [.restrict]
      else if ← isKw .kwAtomic then let _ ← advance; qs := qs ++ [.atomic]
      else break
    ptrs := ptrs ++ [(qs, pattrs)]
  -- direct declarator
  let mut name : Option String := none
  let mut base : List Derived := []
  let mut innerAttrs : List Attr := []
  match (← peek).kind with
  | .ident n =>
    let _ ← advance
    name := some n
  | _ =>
    -- no direct declarator: abstract (`int *`), or a declaration with no declarator (`int;`).
    -- `Parse.Stmt.parseExternalDecl` probes a declarator before delegating to `parseDeclaration`,
    -- so a missing name must not fail here; strictness is enforced by the callers that need it.
    if ← atParamList then
      -- abstract function declarator: `int (int)`, `int ()` — the suffix loop handles the `(`
      pure ()
    else if ← isPunct .lparen then
      let _ ← advance
      let inner ← parseDeclarator h true
      expectPunct .rparen
      name := inner.name
      base := inner.derived
      -- attributes before the inner `*` appertain to the declared entity too
      innerAttrs := inner.attrs
  -- array / function suffixes (a `[[` attribute sequence is not an array suffix)
  let mut suffixes : List Derived := []
  repeat
    if (← isPunct .lbracket) && (← isPunctAt 1 .lbracket) then
      break
    else if ← isPunct .lbracket then
      suffixes := suffixes ++ [← parseArraySuffix h]
    else if ← isPunct .lparen then
      suffixes := suffixes ++ [← parseFuncSuffix h allowAbstract]
    else break
  -- trailing attribute sequences appertain to the declared entity; a GNU asm label
  -- `__asm__("name")` after the declarator renames the entity's assembler symbol
  -- (PH3-ASMLABEL): it is carried to Sema as an internal attribute (namespace `""`,
  -- which no user-written attribute can produce)
  let mut asmLabel : Option Attr := none
  if ← atAsmKw then
    let labLoc ← curLoc
    let _ ← advance
    expectPunct .lparen
    let mut toks : Array Token := #[]
    unless ← isPunct .rparen do
      repeat
        match (← peek).kind with
        | .strLit _ _ => toks := toks.push (← advance)
        | _ => break
    expectPunct .rparen
    if toks.isEmpty then
      failHere "expected string literal in asm label"
    -- an asm label belongs to a *declaration* only: a function definition's declarator
    -- cannot carry one (`int f(void) __asm__("g") { ... }`), GCC and clang both reject it
    -- with this message (PH3-ASMLABEL review)
    if ← isPunct .lbrace then
      failHere "expected ',' or ';' before '{' token"
    asmLabel := some { ns := some "", name := "asm", args := some toks, loc := labLoc }
  let attrs ← parseAttributes h
  -- the leftmost `*` is the outermost pointer, so the pointer list is reversed
  let derived := base ++ suffixes ++ (ptrs.reverse.map (fun (qs, as) => .pointer qs as))
  return { name := name, loc := loc, derived := derived,
           attrs := leadAttrs ++ innerAttrs ++ attrs ++ asmLabel.toList }

/-- type-name (§6.7.7): declaration specifiers + abstract declarator. -/
partial def parseTypeName (h : Hooks) : ParserM TypeName := do
  let specs ← parseDeclSpecs h
  let d ← parseDeclarator h true
  return { specs := specs, decl := d }

-- Initializers (§6.7.10)

/-- designator-list: `[ constant-expr ]` and `. member` repeated. -/
private partial def parseDesignators (h : Hooks) : ParserM (List Designator) := do
  let mut ds : List Designator := []
  repeat
    if ← isPunct .lbracket then
      let _ ← advance
      ds := ds ++ [.index (← h.condExpr)]
      expectPunct .rbracket
    else if ← isPunct .dot then
      let _ ← advance
      ds := ds ++ [.field (← expectIdent)]
    else break
  return ds

/-- initializer: assignment-expression | `{ initializer-list ,? }` | `{ }` -/
partial def parseInitializer (h : Hooks) : ParserM Initializer := do
  if ← isPunct .lbrace then
    let loc ← curLoc
    let _ ← advance
    if ← acceptPunct .rbrace then do
      if (← getOpts).preC23 then
        pedanticOnce loc "ISO C does not allow empty initializer braces before C23"
      return .list [] loc
    let mut items : List (List Designator × Initializer) := []
    repeat
      let desigs ← parseDesignators h
      unless desigs.isEmpty do expectPunct .assign
      let init ← parseInitializer h
      items := items ++ [(desigs, init)]
      unless ← acceptPunct .comma do break
      if ← isPunct .rbrace then break
    expectPunct .rbrace
    return .list items loc
  return .expr (← h.assignExpr)

-- Declarations (§6.7)

/-- After `static_assert`: `( constant-expression , string-literal? ) ;` -/
private partial def parseStaticAssertTail (h : Hooks) : ParserM (Expr × Option String) := do
  expectPunct .lparen
  let c ← h.condExpr
  let msg ← if ← acceptPunct .comma then
    match (← peek).kind with
    | .strLit _ _ =>
      let t ← advance
      let s := t.spelling
      -- strip the surrounding quotes of a plain string literal spelling
      pure (some (if s.length ≥ 2 then s.drop 1 |>.dropRight 1 else s))
    | _ => failHere "expected string literal"
  else do
    pure none
  if (← getOpts).preC23 && msg.isNone then
    pedanticOnce (← curLoc) "ISO C does not support 'static_assert' without a message before C23"
  expectPunct .rparen
  expectPunct .semi
  return (c, msg)

end

/-- declaration: `attrs? specs? init-declarator-list? ;` | `static_assert-declaration`
    | attribute-declaration `[[...]];`. Registers declared names (typedef vs ordinary). -/
partial def parseDeclaration (h : Hooks) : ParserM Decl := do
  let loc ← curLoc
  if ← isKw .kwStaticAssert then
    let _ ← advance
    let (c, msg) ← parseStaticAssertTail h
    return .staticAssert c msg loc
  let attrs ← parseAttributes h
  if ← acceptPunct .semi then
    return .attrDecl attrs loc
  let specs ← parseDeclSpecs h
  let isTypedef := specs.any (fun s => s matches .storage .typedef)
  let mut inits : List InitDeclarator := []
  unless ← isPunct .semi do
    repeat
      let d ← parseDeclarator h false
      if let some n := d.name then declareName n isTypedef
      let init ← if ← acceptPunct .assign then pure (some (← h.initializer)) else pure none
      inits := inits ++ [{ decl := d, init := init }]
      unless ← acceptPunct .comma do break
  -- error recovery (phase 2): a missing `;` is reported and the declaration is kept when a
  -- synchronisation token follows (`}`, eof, or the start of the next declaration); otherwise
  -- the failure propagates to the caller's recovery
  unless ← acceptPunct .semi do
    let t ← peek
    let d : Diag := { loc := t.loc, msg := s!"expected ';' (at '{t.spelling}')" }
    if (← isEof) || (← isPunct .rbrace) || (← h.startsTypeName) then
      report d
    else
      throw d
  return .normal attrs specs inits loc

end C23.Parse

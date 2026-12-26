/-
  C23.Parse.Stmt — statements (§6.8, Annex A.2.3) and external definitions (§6.9, Annex A.2.4):
  labeled statements (incl. C23 labels before declarations / at end of blocks), compound statements
  with block scopes, expression statements, selection, iteration (incl. `for` with declaration),
  jump statements, attribute-specifier-sequences on statements, function definitions,
  and the translation unit.

  OWNER: task W2-PSTMT.
-/
import C23.Parse.Decl
import C23.Parse.Monad

namespace C23.Parse
open C23.AST

/-- Is the current token an identifier? -/
def peekIsIdent : ParserM Bool := do
  match (← peek).kind with
  | .ident _ => pure true
  | _ => pure false

/-- Does the current position start a C23 label (`identifier :`)? Labels live in their own
    namespace, so this is checked before typedef-name disambiguation. -/
def atLabel : ParserM Bool := do
  return (← peekIsIdent) && (← isPunctAt 1 .colon)

/- ### AF-PRAGMA: rounding-mode scope pragmas (C23 §7.6.2) -/

/-- The AST marker of a rounding-mode scope (C23 §7.6.2): a call to a reserved identifier
    that Sema lowers to the save/set/restore sequence of the scope. -/
def roundScopeMarker (isDec : Bool) (dir : String) (loc : SrcLoc) : Expr :=
  .call (.ident (if isDec then "__fenv_dec_round_scope" else "__fenv_round_scope") loc)
        [.ident dir loc] loc

/-- Does the forwarded `#pragma STDC FENV_ROUND` / `FENV_DEC_ROUND` directive line start
    here?  The preprocessor validates these lines (C23 §6.10.10, Annex F) and forwards the
    well-formed ones to the parser, which implements the §7.6.2 scope semantics.  Consumes
    the whole directive line and returns the pragma's (decimal?, direction) spelling. -/
partial def atStdcRoundPragma : ParserM (Option (Bool × String)) := do
  if !(← isPunct .hash) then return none
  match (← peekN 1).kind, (← peekN 2).kind, (← peekN 3).kind with
  | .ident "pragma", .ident "STDC", .ident name =>
    let isDec := name == "FENV_DEC_ROUND"
    if !(name == "FENV_ROUND" || isDec) then return none
    let dir := match (← peekN 4).kind with | .ident d => d | _ => ""
    if dir.isEmpty then return none
    let line := (← peek).loc.line
    for _ in [0:5] do let _ ← advance
    while !(← isEof) && (← curLoc).line == line do let _ ← advance
    return some (isDec, dir)
  | _, _, _ => return none

/- ### GNU-style inline assembly (docs/PHASE2.md §7) -/

/-- Decode the code units of a string-literal token into a `String`. Plain/UTF-8 literals carry
    UTF-8 bytes; the wide encodings carry one character per code unit. -/
private partial def asmBytesToStr : List Nat → String
  | [] => ""
  | b :: rest =>
    let cp : Nat :=
      if b < 0x80 then b
      else if b < 0xC0 then 0xFFFD
      else if b < 0xE0 then
        match rest with
        | c :: _ => (b % 0x20) * 0x40 + (c % 0x40)
        | _ => 0xFFFD
      else if b < 0xF0 then
        match rest with
        | c :: d :: _ => (b % 0x10) * 0x1000 + (c % 0x40) * 0x40 + (d % 0x40)
        | _ => 0xFFFD
      else
        match rest with
        | c :: d :: e :: _ =>
          (b % 0x08) * 0x40000 + (c % 0x40) * 0x1000 + (d % 0x40) * 0x40 + (e % 0x40)
        | _ => 0xFFFD
    let rest' : List Nat :=
      if b < 0xC0 then rest
      else if b < 0xE0 then match rest with | _ :: r => r | [] => []
      else if b < 0xF0 then match rest with | _ :: _ :: r => r | _ => []
      else match rest with | _ :: _ :: _ :: r => r | _ => []
    String.singleton (Char.ofNat cp) ++ asmBytesToStr rest'

private def asmStringOfUnits (enc : Encoding) (units : Array Nat) : String :=
  if enc == .plain || enc == .utf8 then
    asmBytesToStr units.toList
  else
    (units.toList.map (fun u => String.singleton (Char.ofNat u))).foldl (· ++ ·) ""

/-- The string-literal token(s) at the current position, concatenated (the lexer already
    concatenates adjacent literals; this also accepts a single literal). -/
private partial def parseAsmStrings : ParserM String := do
  let mut s := ""
  let mut any := false
  repeat
    let t ← peek
    match t.kind with
    | .strLit enc units =>
      s := s ++ asmStringOfUnits enc units
      any := true
      let _ ← advance
    | _ => break
  unless any do
    failHere "expected string literal"
  return s

/-- asm-operand-list: `[ name ]? string-literal ( assignment-expression )`, comma-separated. -/
private partial def parseAsmOperandList (h : Hooks) : ParserM (List AsmOperand) := do
  let mut out : List AsmOperand := []
  repeat
    let name ←
      if ← isPunct .lbracket then do
        let _ ← advance
        let n ← expectIdent
        expectPunct .rbracket
        pure (some n)
      else
        pure none
    let c ← parseAsmStrings
    expectPunct .lparen
    let e ← h.assignExpr
    expectPunct .rparen
    out := out ++ [{ name := name, constraint := c, e := e }]
    unless ← acceptPunct .comma do break
  return out

private partial def parseAsmStringList : ParserM (List String) := do
  let mut out : List String := []
  repeat
    out := out ++ [← parseAsmStrings]
    unless ← acceptPunct .comma do break
  return out

/-- Is the next token the start of an asm operand (`[name]? "c" (expr)`)? A string not
    followed by `(` or `(`-like punctuation is a bare clobber string instead. -/
private def atAsmOperandStart : ParserM Bool := do
  if ← isPunct .lbracket then
    return true
  match (← peek).kind with
  | .strLit _ _ => return (← isPunctAt 1 .lparen) || (← isPunctAt 1 .lbracket)
  | _ => return false

/-- Is the next token a string literal (a clobber)? -/
private def atAsmBareString : ParserM Bool := do
  match (← peek).kind with
  | .strLit _ _ => return true
  | _ => return false

private partial def parseAsmLabelList : ParserM (List String) := do
  let mut out : List String := []
  repeat
    out := out ++ [← expectIdent]
    unless ← acceptPunct .comma do break
  return out

/-- Parse the body of an `asm` statement after the keyword: `[qualifiers] ( template [:
    outputs [: inputs [: clobbers [: labels]]]] )`. -/
private partial def asmStmtBody (h : Hooks) : ParserM AsmStmt := do
  let mut isVolatile := false
  let mut isInline := false
  let mut isGotoKw := false
  repeat
    if ← acceptKw .kwVolatile then isVolatile := true
    else if ← acceptKw .kwInline then isInline := true
    else if ← acceptKw .kwGoto then isGotoKw := true
    else break
  expectPunct .lparen
  let template ← parseAsmStrings
  let mut outs : List AsmOperand := []
  let mut ins : List AsmOperand := []
  let mut clobbers : List String := []
  let mut labels : List String := []
  let mut basic := true
  -- Sections are `:`-separated (outputs, inputs, clobbers, goto labels); `::` is one token
  -- spanning two separators (the section between them is empty). A bare string list where an
  -- operand list would start is the clobber list.
  let mut colons := 0
  repeat
    let n ←
      if ← acceptPunct .colon then pure 1
      else if ← acceptPunct .coloncolon then pure 2
      else pure 0
    if n == 0 then break
    colons := colons + n
    basic := false
    unless (← isPunct .colon) || (← isPunct .coloncolon) || (← isPunct .rparen) do
      if colons == 1 then
        if ← atAsmOperandStart then
          outs ← parseAsmOperandList h
        else if ← atAsmBareString then
          clobbers ← parseAsmStringList
      else if colons == 2 then
        if ← atAsmOperandStart then
          ins ← parseAsmOperandList h
        else if ← atAsmBareString then
          clobbers ← parseAsmStringList
      else if colons == 3 then
        clobbers ← parseAsmStringList
      else
        labels ← parseAsmLabelList
  expectPunct .rparen
  return { template := template, outputs := outs, inputs := ins, clobbers := clobbers,
           labels := labels, isVolatile := isVolatile, isInline := isInline,
           isGoto := isGotoKw, basic := basic }
partial def parseStatement (h : Hooks) : ParserM Stmt := do
  let loc ← curLoc
  let attrs ← h.attributes
  if ← isPunct .lbrace then h.compound
  else if ← acceptKw .kwIf then
    expectPunct .lparen
    let c ← h.expr
    expectPunct .rparen
    let t ← h.statement
    let e : Option Stmt ← if ← acceptKw .kwElse then pure (some (← h.statement)) else pure none
    return .if_ attrs c t e loc
  else if ← acceptKw .kwSwitch then
    expectPunct .lparen
    let e ← h.expr
    expectPunct .rparen
    return .switch_ attrs e (← h.statement) loc
  else if ← acceptKw .kwWhile then
    expectPunct .lparen
    let c ← h.expr
    expectPunct .rparen
    return .while_ attrs c (← h.statement) loc
  else if ← acceptKw .kwDo then
    let b ← h.statement
    expectKw .kwWhile
    expectPunct .lparen
    let c ← h.expr
    expectPunct .rparen
    expectPunct .semi
    return .doWhile attrs b c loc
  else if ← acceptKw .kwFor then
    expectPunct .lparen
    pushScope
    let init : ForInit ←
      if ← acceptPunct .semi then pure .none
      else if ← h.startsTypeName then pure (.decl (← h.declaration))
      else do
        let e ← h.expr
        expectPunct .semi
        pure (.expr e)
    let cond : Option Expr ← if ← isPunct .semi then pure none else pure (some (← h.expr))
    expectPunct .semi
    let step : Option Expr ← if ← isPunct .rparen then pure none else pure (some (← h.expr))
    expectPunct .rparen
    let body ← h.statement
    popScope
    return .for_ attrs init cond step body loc
  else if ← acceptKw .kwReturn then
    if ← acceptPunct .semi then return .return_ none loc
    let e ← h.expr
    expectPunct .semi
    return .return_ (some e) loc
  else if ← acceptKw .kwGoto then
    let n ← expectIdent
    expectPunct .semi
    return .goto_ n loc
  else if ← acceptKw .kwBreak then
    expectPunct .semi
    return .break_ loc
  else if ← acceptKw .kwContinue then
    expectPunct .semi
    return .continue_ loc
  else if ← acceptKw .kwCase then
    let lo ← h.condExpr
    -- GNU extension: `case lo ... hi:` (a range label).  `1 ... 5` with whitespace lexes as
    -- `.ellipsis`; `1...5` is one pp-number (like GCC, which rejects it as a bad constant).
    if (← acceptPunct .ellipsis) then
      let hi ← h.condExpr
      expectPunct .colon
      return .caseRange lo hi (← h.statement) loc
    else
      expectPunct .colon
      return .case_ lo (← h.statement) loc
  else if ← acceptKw .kwDefault then
    expectPunct .colon
    return .default_ (← h.statement) loc
  else if ← atAsmKw then
    let _ ← advance
    let a ← asmStmtBody h
    expectPunct .semi
    return .asm a loc
  else if ← acceptPunct .semi then
    return .expr attrs none loc
  else if ← atLabel then
    let n ← expectIdent
    let _ ← advance -- ':'
    let lattrs ← h.attributes
    let s ← h.statement
    return .labeled n (attrs ++ lattrs) s loc
  else
    let e ← h.expr
    expectPunct .semi
    return .expr attrs (some e) loc

/-- A `case`/`default` label run followed by a declaration (C23 §6.8.1): consume the labels and
    return the nested case/default statements with empty bodies (the declaration itself is parsed
    as the next block item); `none` (position restored) when no declaration follows. -/
private partial def caseLabelsBeforeDecl (h : Hooks) : ParserM (Option Stmt) := do
  let p ← mark
  -- one label: `(lo, hi?)` — `hi = none` for a plain `case lo:` / `default:`
  let mut labels : List ((Option Expr × Option Expr) × SrcLoc) := []
  repeat
    let loc ← curLoc
    if ← acceptKw .kwCase then
      let lo ← h.condExpr
      if (← acceptPunct .ellipsis) then
        let hi ← h.condExpr
        unless ← acceptPunct .colon do failHere "expected ':'"
        labels := labels ++ [((some lo, some hi), loc)]
      else
        unless ← acceptPunct .colon do failHere "expected ':'"
        labels := labels ++ [((some lo, none), loc)]
    else if ← acceptKw .kwDefault then
      unless ← acceptPunct .colon do failHere "expected ':'"
      labels := labels ++ [((none, none), loc)]
    else break
  unless !labels.isEmpty && (← h.startsTypeName) do
    reset p
    return none
  if (← getOpts).preC23 then
    pedanticAt (← curLoc) "ISO C does not allow a label to precede a declaration before C23"
  let mut s : Option Stmt := none
  for (e, loc) in labels.reverse do
    let body := s.getD (.expr [] none loc)
    s := some (match e with
      | (some lo, some hi) => .caseRange lo hi body loc
      | (some lo, none) => .case_ lo body loc
      | (none, _) => .default_ body loc)
  return s

partial def parseCompound (h : Hooks) : ParserM Stmt := do
  let loc ← curLoc
  expectPunct .lbrace
  pushScope
  let mut items : List BlockItem := []
  while !(← isPunct .rbrace) do
    if ← isEof then failHere "expected '}'"
    let ploc ← curLoc
    if let some (isDec, dir) ← atStdcRoundPragma then
      -- AF-PRAGMA (C23 §7.6.2): a rounding-mode scope pragma opens a scope for the rest
      -- of the compound statement; it must appear at the start of the block (labels may
      -- precede it), otherwise it is a constraint violation and is not applied.
      if items.any (fun it => match it with | .label _ _ _ => false | _ => true) then
        report { loc := ploc, msg := "'#pragma STDC FENV_ROUND' / '#pragma STDC FENV_DEC_ROUND' must appear at the start of a compound statement or at file scope" }
      else
        unless dir == "FE_DYNAMIC" || dir == "FE_DEC_DYNAMIC" do
          items := items ++ [.stmt (.expr [] (some (roundScopeMarker isDec dir ploc)) ploc)]
    if ← atLabel then
      -- C23 (§6.8.1): a label may precede a declaration or appear at the end of a block.
      let lloc ← curLoc
      let n ← expectIdent
      let _ ← advance -- ':'
      let lattrs ← h.attributes
      if (← getOpts).preC23 then
        if ← isPunct .rbrace then
          pedanticAt lloc "ISO C does not allow a label at the end of a compound statement before C23"
        else if ← h.startsTypeName then
          pedanticAt lloc "ISO C does not allow a label to precede a declaration before C23"
      items := items ++ [.label n lattrs lloc]
    else
      -- C23 (§6.8.1): a case/default label may precede a declaration, like any label
      match ← caseLabelsBeforeDecl h with
      | some s => items := items ++ [.stmt s]
      | none =>
        -- phase 2: statement-level error recovery (the error is recorded in `PState.diags`)
        let iloc ← curLoc
        let item ← recoverTo (do
            if ← h.startsTypeName then return BlockItem.decl (← h.declaration)
            else return BlockItem.stmt (← h.statement))
          (BlockItem.stmt (.expr [] none iloc))
        items := items ++ [item]
  expectPunct .rbrace
  popScope
  return .compound items loc

/-- The identifier list of an old-style (K&R) function declarator, if any. -/
def krIdentifierList : List Derived → List String
  | ds => (ds.filterMap (fun d => match d with | .funcOld names _ => some names | _ => none)).headD []

def parseExternalDecl (h : Hooks)
    (declSpecs : ParserM (List DeclSpec)) (declarator : ParserM Declarator) : ParserM ExternalDecl := do
  let loc ← curLoc
  -- file-scope basic asm: `asm ( template ) ;`
  if ← atAsmKw then
    let _ ← advance
    expectPunct .lparen
    let template ← parseAsmStrings
    expectPunct .rparen
    expectPunct .semi
    return .asm template loc
  let start ← mark
  let attrs ← h.attributes
  let specs ← declSpecs
  let d ← declarator
  -- K&R function definition: `int f(a, b) int a; char *b; { ... }`
  if krIdentifierList d.derived != [] && !(← isPunct .semi) then
    if let some n := d.name then declareName n false
    pushScope
    for nm in krIdentifierList d.derived do
      declareName nm false
    let mut krDecls : List Decl := []
    while ← h.startsTypeName do
      krDecls := krDecls ++ [← h.declaration]
    let body ← h.compound
    popScope
    return .funcDefKR attrs specs d krDecls body loc
  if ← isPunct .lbrace then
    if let some n := d.name then declareName n false
    -- parameters are in a scope enclosing the function body's block scope
    pushScope
    for der in d.derived.take 1 do
      match der with
      | .func ps _ _ => for p in ps do if let some n := p.decl.name then declareName n false
      | _ => pure ()
    let body ← h.compound
    popScope
    return .funcDef attrs specs d body loc
  else
    reset start
    return .decl (← h.declaration)

end C23.Parse

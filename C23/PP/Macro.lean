/-
  C23.PP.Macro — macro replacement (§6.10.5): object-like and function-like macros, argument
  pre-expansion, `#` stringizing, `##` token pasting, `__VA_ARGS__`, `__VA_OPT__` (C23), rescanning
  with hide sets (Prosser's algorithm), dynamic builtins `__FILE__ __LINE__ __DATE__ __TIME__`,
  `_Pragma` operator is left for the directive layer (emit as-is).

  Implementation outline (Prosser's algorithm, stream-splicing formulation):

  * `expandTokens` walks the token array, keeping the already-expanded prefix `out` and the
    remaining `input`.  A macro invocation is *replaced* by its substitution in the input stream
    (the rest of the input follows it), so rescanning naturally considers the tokens that follow
    the invocation — e.g. an object-like macro that expands to a function-like macro name picks
    up the following `(...)` as its argument list.
  * Hide sets: every token produced from a macro body carries the invoked macro's name on top of
    the hide set of the invocation token; a token whose hide set contains its own name is never
    expanded again (blue paint).  This makes self-referential and mutually recursive macros
    terminate and reproduce themselves.
  * `#` stringizes the *unexpanded* argument; `##` pastes the last emitted token with the first
    token of the following (unexpanded) substitution unit and the result must re-lex to exactly
    one pp-token; `__VA_OPT__(...)` substitutes its content iff the variable arguments are
    non-empty.
-/
import C23.PP.Types
import C23.Lex.PPTok

namespace C23.PP

/-! ## Token helpers -/

/-- Is `t` the punctuator `s`? -/
def isPunct (t : PPToken) (s : String) : Bool := t.kind == .punct && t.text == s

/-- Is `t` the paste operator `##` (or its digraph spelling `%:%:`)? -/
def isPasteOp (t : PPToken) : Bool := t.kind == .punct && (t.text == "##" || t.text == "%:%:")

/-- Escape `\` and `"` for inclusion inside a string literal spelling. -/
def escapeStr (s : String) : String :=
  s.foldl (fun acc c => if c == '"' || c == '\\' then (acc.push '\\').push c else acc.push c) ""

/-- `#`-stringize an argument: the argument's tokens, separated by single spaces where white
    space preceded them, with `\` and `"` escaped. -/
def stringize (toks : Array PPToken) : String := Id.run do
  let mut s := "\""
  let mut first := true
  for t in toks do
    let sp := if t.kind == .strLit || t.kind == .charConst then escapeStr t.text else t.text
    if !first && t.spaceBefore then s := s ++ " "
    s := s ++ sp
    first := false
  return s ++ "\""

/-! ## Placemarker tokens (§6.10.4.1) -/

/-- The placemarker token: produced when a `##` operand is empty (an empty argument or an empty
    `__VA_OPT__` expansion). It participates in further pastes (absorbing the other operand) and
    is removed when the replacement list is finished. The empty spelling cannot be produced by
    the lexer, so it is unambiguous. -/
def placemarker : PPToken := { kind := .other, text := "" }

/-- Is `t` the placemarker token? -/
def isPlacemarker (t : PPToken) : Bool := t.kind == .other && t.text == ""

/-- Remove placemarker tokens: they only live inside a replacement list. -/
def stripPlacemarkers (toks : Array PPToken) : Array PPToken :=
  toks.filter (fun t => !isPlacemarker t)

/-! ## Argument collection -/

/-- Worker for `collectArgs`: `depth` = parenthesis nesting above the argument level,
    `j` = cursor, `args` = arguments collected so far (the last one still open).
    Returns the arguments and the index just past the closing `)`. -/
partial def collectLoop (input : Array PPToken) (openLoc : SrcLoc) (depth j : Nat)
    (args : Array (Array PPToken)) : CResult (Array (Array PPToken) × Nat) :=
  if j ≥ input.size then
    .error { loc := openLoc, msg := "unterminated argument list in macro invocation" }
  else
    let t := input[j]!
    let pushTok (as : Array (Array PPToken)) (t : PPToken) : Array (Array PPToken) :=
      as.modify (as.size - 1) (·.push t)
    if isPunct t "(" then
      collectLoop input openLoc (depth + 1) (j + 1) (pushTok args t)
    else if isPunct t ")" then
      if depth == 1 then .ok (args, j + 1)
      else collectLoop input openLoc (depth - 1) (j + 1) (pushTok args t)
    else if isPunct t "," && depth == 1 then
      collectLoop input openLoc depth (j + 1) (args.push #[])
    else
      collectLoop input openLoc depth (j + 1) (pushTok args t)

/-- Collect the arguments of a function-like macro invocation whose opening `(` is at
    `input[openIdx]`: top-level commas split them, an empty invocation is one empty argument. -/
partial def collectArgs (input : Array PPToken) (openIdx : Nat) :
    CResult (Array (Array PPToken) × Nat) :=
  collectLoop input input[openIdx]!.loc 1 (openIdx + 1) #[#[]]

/-! ## Parameter substitution -/

/-- Position of `name` in `ps`, searching from index `i`. -/
def findParamIdx (ps : List String) (name : String) (i : Nat) : Option Nat :=
  match ps with
  | [] => none
  | p :: rest => if p == name then some i else findParamIdx rest name (i + 1)

/-- Index of parameter `name` in the argument array: named parameters by position,
    `__VA_ARGS__` is the entry just past the named parameters (variadic macros only). -/
def argIndex (params : List String) (variadic : Bool) (name : String) : Option Nat :=
  if name == "__VA_ARGS__" then
    if variadic then some params.length else none
  else
    findParamIdx params name 0

/-- Index of the `)` matching the `(` at `body[i]` (parenthesizers only). -/
def matchingParen (body : Array PPToken) (i : Nat) : Option Nat := Id.run do
  let mut depth := 0
  let mut j := i + 1
  while j < body.size do
    if isPunct body[j]! "(" then
      depth := depth + 1
    else if isPunct body[j]! ")" then
      if depth == 0 then return some j
      depth := depth - 1
    j := j + 1
  return none

/-- Paste two tokens; the result must re-lex to exactly one pp-token. -/
def pasteTokens (a b : PPToken) : CResult PPToken :=
  match Lex.ppTokenize "<paste>" (a.text ++ b.text) with
  | .ok ts =>
      if ts.size == 1 then
        .ok { ts[0]! with loc := a.loc, spaceBefore := a.spaceBefore, hide := a.hide ++ b.hide, bol := false }
      else
        .error { loc := a.loc,
                 msg := s!"pasting \"{a.text}\" and \"{b.text}\" does not give a valid preprocessing token" }
  | .error d => .error d

/-- Substitute one body token (at index `i`): a parameter (substituted *unexpanded* from
    `args` — the caller chooses between raw and pre-expanded arguments), or a plain token.
    Returns the produced tokens and the next body index. -/
def substUnit (params : List String) (variadic : Bool) (args : Array (Array PPToken))
    (nameHide : List String) (loc : SrcLoc) (body : Array PPToken) (i : Nat) :
    Array PPToken × Nat :=
  let tok := body[i]!
  match argIndex params variadic tok.text with
  | some idx =>
      ((args[idx]!).map (fun a => { a with loc := loc, hide := nameHide ++ a.hide, bol := false }), i + 1)
  | none =>
      (#[{ tok with hide := nameHide ++ tok.hide }], i + 1)

/-- Substitute parameters in a macro body: raw arguments in `rawArgs`, fully pre-expanded
    arguments in `expArgs` (`__VA_ARGS__` is the last entry of each when variadic).
    `#` stringizes the raw argument; `##` pastes inline (left to right); parameters not adjacent
    to `##` are substituted with their pre-expansion. -/
partial def substBody (params : List String) (variadic : Bool) (rawArgs : Array (Array PPToken))
    (expArgs : Array (Array PPToken)) (nameHide : List String) (body : Array PPToken) (loc : SrcLoc) :
    CResult (Array PPToken) := do
  let mut out : Array PPToken := #[]
  let mut i := 0
  while i < body.size do
    let tok := body[i]!
    -- `#` stringize: `#` immediately followed by a parameter name
    if (tok.kind == .punct && (tok.text == "#" || tok.text == "%:"))
        && i + 1 < body.size && body[i+1]!.kind == .ident then
      if body[i+1]!.text == "__VA_OPT__" && i + 2 < body.size
          && isPunct body[i+2]! "(" then
        -- `# __VA_OPT__ ( content )`: stringize the expanded, placemarker-stripped content
        match matchingParen body (i + 2) with
        | none => throw { loc := loc, msg := "unterminated __VA_OPT__" }
        | some j =>
          let content := body.extract (i + 3) j
          let sub : Array PPToken ←
            if variadic && !(expArgs[params.length]!).isEmpty then
              substBody params variadic rawArgs expArgs nameHide content loc
            else
              pure #[]
          out := out.push { kind := .strLit, text := stringize (stripPlacemarkers sub), loc := loc, spaceBefore := tok.spaceBefore, hide := nameHide }
          i := j + 1
      else
        match argIndex params variadic body[i+1]!.text with
        | some idx =>
            out := out.push { kind := .strLit, text := stringize rawArgs[idx]!, loc := loc, spaceBefore := tok.spaceBefore, hide := nameHide }
            i := i + 2
        | none =>
            out := out.push tok
            i := i + 1
    else if isPasteOp tok then
      -- paste the last emitted token with the first token of the next substitution unit
      i := i + 1
      if i ≥ body.size then
        -- `##` at the end of the body: the right operand is a placemarker, the paste is a no-op
        continue
      let (unit, i') := substUnit params variadic rawArgs nameHide loc body i
      i := i'
      -- an empty operand becomes a placemarker (§6.10.4.1), it does not vanish
      let unit := if unit.isEmpty then #[placemarker] else unit
      if out.isEmpty then
        out := unit
      else
        let a := out[out.size - 1]!
        let b := unit[0]!
        if isPlacemarker a then
          -- the placemarker absorbs the paste: only the right operand survives
          out := out.pop ++ unit
        else if isPlacemarker b then
          out := out.pop ++ #[a] ++ unit.extract 1 unit.size
        else
          let glued ← pasteTokens a b
          out := out.pop ++ #[glued] ++ unit.extract 1 unit.size
    else if tok.kind == .ident && tok.text == "__VA_OPT__"
        && i + 1 < body.size && isPunct body[i+1]! "(" then
      -- `__VA_OPT__ ( content )`: substitute `content` iff the variable arguments are non-empty
      match matchingParen body (i + 1) with
      | none => throw { loc := loc, msg := "unterminated __VA_OPT__" }
      | some j =>
          let content := body.extract (i + 2) j
          let sub : Array PPToken ←
            if variadic && !(expArgs[params.length]!).isEmpty then
              substBody params variadic rawArgs expArgs nameHide content loc
            else
              pure #[]
          -- an empty `__VA_OPT__` expansion adjacent to `##` leaves a placemarker
          if sub.isEmpty && j + 1 < body.size && isPasteOp body[j+1]! then
            out := out.push placemarker
          out := out ++ sub
          i := j + 1
    else
      -- a parameter adjacent to `##` is substituted unexpanded
      let nextIsPaste := i + 1 < body.size && isPasteOp body[i+1]!
      let (unit, i') := substUnit params variadic (if nextIsPaste then rawArgs else expArgs) nameHide loc body i
      -- an empty substitution adjacent to `##` leaves a placemarker (§6.10.4.1)
      let unit := if unit.isEmpty && nextIsPaste then #[placemarker] else unit
      out := out ++ unit
      i := i'
  return out

/-! ## Expansion -/

/-- Adapt the collected arguments to the macro's arity: a single empty argument becomes no
    argument for a zero-parameter macro; for a variadic macro all arguments beyond the named
    parameters (including the separating commas) form `__VA_ARGS__`. -/
def adjustArity (variadic : Bool) (n : Nat) (args : Array (Array PPToken)) : Array (Array PPToken) :=
  if variadic then
    Id.run do
      let named := args.extract 0 (min n args.size)
      let mut va : Array PPToken := #[]
      let mut k := n
      let mut first := true
      while k < args.size do
        if !first then va := va.push { kind := .punct, text := ",", loc := {} }
        va := va ++ args[k]!
        first := false
        k := k + 1
      return named.push va
  else if n == 0 && args.size == 1 && (args[0]!).isEmpty then
    #[]
  else
    args

mutual
/-- Fully macro-replace a token sequence. Tokens carry their own locations.
    Function-like macro invocations may span the whole sequence (the caller passes complete lines
    or, for text, all tokens up to the next directive). Mutually recursive with `expandLoop`
    (argument pre-expansion). -/
partial def expandTokens (env : MacroEnv) (input : Array PPToken) : CResult (Array PPToken) :=
  expandLoop env #[] input

/-- Worker: `out` is the already-expanded prefix, `input` the remaining tokens. -/
partial def expandLoop (env : MacroEnv) (out : Array PPToken) (input : Array PPToken) :
    CResult (Array PPToken) := do
  if input.isEmpty then
    return out
  let t := input[0]!
  let rest := input.extract 1 input.size
  if t.kind != .ident || t.hide.contains t.text then
    expandLoop env (out.push t) rest
  else match env.macros.get? t.text with
  | none => expandLoop env (out.push t) rest
  | some m =>
    if m.builtin then
      -- dynamic builtins: `__FILE__ __LINE__ __DATE__ __TIME__`
      let tok : PPToken :=
        if t.text == "__LINE__" then
          { kind := .number, text := toString t.loc.line, loc := t.loc,
            spaceBefore := t.spaceBefore, bol := t.bol }
        else
          let v := if t.text == "__FILE__" then "\"" ++ escapeStr t.loc.file ++ "\""
                   else if t.text == "__DATE__" then env.cfg.date
                   else env.cfg.time
          { kind := .strLit, text := v, loc := t.loc, spaceBefore := t.spaceBefore, bol := t.bol }
      expandLoop env (out.push tok) rest
    else match m.params with
    | none =>
      -- object-like: run the replacement list through substBody so `##` pastes (§6.10.4.3),
      -- then splice the hide-set-tagged substitution in front of the remaining input
      let sub ← substBody [] false #[] #[] (t.text :: t.hide) m.body t.loc
      let sub := sub.map (fun b => { b with loc := t.loc, bol := false })
      let sub := if sub.isEmpty then sub
                 else sub.modify 0 (fun b => { b with spaceBefore := t.spaceBefore, bol := t.bol })
      expandLoop env out (stripPlacemarkers sub ++ rest)
    | some params =>
      -- function-like: only an invocation `name(` counts
      if rest.isEmpty || !(isPunct rest[0]! "(") then
        expandLoop env (out.push t) rest
      else
        let (rawArgs0, next) ← collectArgs input 1
        let rawArgs := adjustArity m.variadic params.length rawArgs0
        let need := params.length + (if m.variadic then 1 else 0)
        if rawArgs.size != need then
          throw { loc := t.loc,
                  msg := s!"macro \"{t.text}\" passed {rawArgs0.size} argument(s) but takes {params.length}{if m.variadic then " or more" else ""}" }
        let expArgs ← rawArgs.mapM (fun a => expandTokens env a)
        let sub ← substBody params m.variadic rawArgs expArgs (t.text :: t.hide) m.body t.loc
        let sub := stripPlacemarkers sub
        -- C23 6.10.10.1: a `__FILE__`/`__LINE__` builtin that surfaces from a replacement
        -- list — from the macro body, an argument or a nested expansion — is evaluated at
        -- the point of the *invocation*, not at the definition site.  The standard does not
        -- pin down which line a call that spans several lines reports: gcc takes the line
        -- of the macro name, clang the line of the closing `)`.  This implementation
        -- follows gcc: every token the substitution produces carries the macro name's
        -- location, and nested macro invocations inside the substitution inherit it
        -- through their own tokens.
        let sub := sub.map (fun b => { b with loc := t.loc, bol := false })
        let sub := if sub.isEmpty then sub
                   else sub.modify 0 (fun b => { b with spaceBefore := t.spaceBefore, bol := t.bol })
        -- splice the substitution in front of the remaining input: rescanning must see it
        expandLoop env out (sub ++ input.extract next input.size)
end

end C23.PP

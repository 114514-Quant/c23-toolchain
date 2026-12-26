/-
  C23.Parse.Main — LOCKED (Leader-owned): ties the parser's mutual recursion together.
  `parseTranslationUnit` is the stage entry point used by the driver.
-/
import C23.Parse.Expr
import C23.Parse.Decl
import C23.Parse.Stmt
import C23.Sema.Main

namespace C23.Parse
open C23.AST

/-- Nesting fuel: each hook call consumes one unit. Hooks are rebuilt lazily inside closures,
    so a large fuel costs nothing up front. -/
def mkHooks : Nat → Hooks
  | 0 => Hooks.exhausted
  | n + 1 =>
    { expr := fun s => parseExpr (mkHooks n) s
      assignExpr := fun s => parseAssignExpr (mkHooks n) s
      condExpr := fun s => parseCondExpr (mkHooks n) s
      typeName := fun s => parseTypeName (mkHooks n) s
      initializer := fun s => parseInitializer (mkHooks n) s
      startsTypeName := fun s => startsTypeName (mkHooks n) s
      declaration := fun s => parseDeclaration (mkHooks n) s
      statement := fun s => parseStatement (mkHooks n) s
      compound := fun s => parseCompound (mkHooks n) s
      attributes := fun s => parseAttributes (mkHooks n) s }

def defaultFuel : Nat := 100000

/-- AF-PRAGMA (C23 §7.6.2): at file scope a rounding-mode pragma opens a scope that
    extends to the end of the translation unit (`FE_DYNAMIC` / `FE_DEC_DYNAMIC` end it);
    the pending direction is applied to the body of the next function definition. -/
private def withRoundPending (pending : Option (Bool × String)) (d : ExternalDecl) : ExternalDecl :=
  match pending with
  | none => d
  | some (isDec, dir) =>
    let mark (body : Stmt) : Stmt :=
      match body with
      | .compound items l =>
        .compound (.stmt (.expr [] (some (roundScopeMarker isDec dir l)) l) :: items) l
      | other => other
    match d with
    | .funcDef attrs specs decl body loc => .funcDef attrs specs decl (mark body) loc
    | .funcDefKR attrs specs decl kr body loc => .funcDefKR attrs specs decl kr (mark body) loc
    | other => other

partial def parseTUItems (h : Hooks) (pending : Option (Bool × String)) (acc : Array ExternalDecl) : ParserM (Array ExternalDecl) := do
  if ← isEof then return acc
  -- stray `;` at file scope is allowed (empty declaration) in many compilers: accept it
  if ← acceptPunct .semi then return ← parseTUItems h pending acc
  match ← atStdcRoundPragma with
  | some (isDec, dir) =>
    let pending := if dir == "FE_DYNAMIC" || dir == "FE_DEC_DYNAMIC" then none else some (isDec, dir)
    parseTUItems h pending acc
  | none =>
    let d ← parseExternalDecl h (parseDeclSpecs h) (parseDeclarator h false)
    parseTUItems h pending (acc.push (withRoundPending pending d))

/-- Parse a whole translation unit (token array must end with `eof`). -/
def parseTranslationUnit (toks : Array Token) : CResult TranslationUnit := do
  let h := mkHooks defaultFuel
  let (items, st) ← (parseTUItems h none #[]).run { toks := toks }
  -- phase 2: errors recovered inside compound statements still make this entry point fail
  match st.diags.find? (·.isError) with
  | some d => throw d
  | none => return { decls := items.toList }

/-- Phase 2: like `parseTUItems`, but a syntax error in one external declaration is recorded and
    parsing resumes after that declaration (see `recoverTo`). -/
partial def parseTUItemsRecover (h : Hooks) (pending : Option (Bool × String)) (acc : Array ExternalDecl) : ParserM (Array ExternalDecl) := do
  if ← isEof then return acc
  if ← acceptPunct .semi then return ← parseTUItemsRecover h pending acc
  match ← atStdcRoundPragma with
  | some (isDec, dir) =>
    let pending := if dir == "FE_DYNAMIC" || dir == "FE_DEC_DYNAMIC" then none else some (isDec, dir)
    parseTUItemsRecover h pending acc
  | none =>
    let s0 ← get
    match (parseExternalDecl h (parseDeclSpecs h) (parseDeclarator h false)) s0 with
    | .ok (d, s1) =>
      set s1
      parseTUItemsRecover h pending (acc.push (withRoundPending pending d))
    | .error e =>
      let fileScope := s0.scopes.getLastD {}
      set { s0 with pos := syncPoint s0.toks s0.pos, scopes := [fileScope], diags := s0.diags.push e }
      if (← get).opts.warn.fatalErrors then return acc
      parseTUItemsRecover h pending acc

/-- Phase 2 entry point used by the driver: the translation unit plus every diagnostic of the
    parser (recovered syntax errors, warnings, pedantic diagnostics), in source order. The result is
    `.error` only if parsing could not continue at all. If the array contains an error, the driver
    reports the diagnostics and does not run Sema itself — so when the parse recovered syntax
    errors, Sema is run here on the recovered AST and its diagnostics are appended (GCC keeps
    reporting independent semantic errors after a syntax error; REV-DIAG multi-error). With
    `-Wfatal-errors` the first error stops the compilation instead (GCC behavior). -/
def parseTranslationUnitDiags (toks : Array Token) (opts : LangOpts := {}) :
    CResult (TranslationUnit × Array Diag) := do
  let h := mkHooks defaultFuel
  let (items, st) ← (parseTUItemsRecover h none #[]).run { toks := toks, opts := opts }
  let tu : TranslationUnit := { decls := items.toList }
  if st.diags.any (·.isError) && !opts.warn.fatalErrors then
    match Sema.analyzeDiags tu opts with
    | .ok (_, semaDiags) => return (tu, st.diags ++ semaDiags)
    | .error _ => return (tu, st.diags)
  return (tu, st.diags)

/-- Parse a single expression (used by unit tests). -/
def parseExprOnly (toks : Array Token) : CResult Expr := do
  let h := mkHooks defaultFuel
  let (e, st) ← (do let e ← h.expr; pure e).run { toks := toks }
  match (st.toks.getD st.pos { kind := .eof }).kind with
  | .eof => return e
  | _ => failAt (st.toks.getD st.pos default).loc "trailing tokens after expression"

end C23.Parse

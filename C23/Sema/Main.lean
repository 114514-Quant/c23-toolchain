/-
  C23.Sema.Main — LOCKED (Leader-owned): ties the Sema hooks together and builds the typed TU.
-/
import C23.Sema.Expr
import C23.Sema.ExprOps
import C23.Sema.Decl
import C23.Sema.Init
import C23.Sema.Stmt
import C23.Sema.Attr
import C23.Sema.Lint
import C23.Sema.LintFormat

namespace C23.Sema
open C23.TAST

def mkHooks : Nat → SemaHooks
  | 0 => SemaHooks.exhausted
  | n + 1 =>
    { expr := fun e s => checkExpr (mkHooks n) e s
      rvalue := fun e s => checkRvalue (mkHooks n) e s
      constInt := fun e s => checkConstInt (mkHooks n) e s
      typeName := fun t s => resolveTypeName (mkHooks n) t s
      binary := fun op a b l s => checkBinary (mkHooks n) op a b l s
      convertAssign := fun e t l s => convertAssign (mkHooks n) e t l s
      convertCast := fun e t l s => convertCast (mkHooks n) e t l s
      declaration := fun d s => analyzeDeclaration (mkHooks n) d s
      localInit := fun t i s => checkLocalInit (mkHooks n) t i s
      staticInit := fun t i s => checkStaticInit (mkHooks n) t i s
      stmt := fun st s => checkStmt (mkHooks n) st s }

def defaultFuel : Nat := 100000

/-- Typed TU from the final Sema state. -/
def tunitOf (st : SemaState) : TUnit :=
  let defined : List String := st.funcs.toList.map (·.name) ++ st.globals.toList.map (·.name)
  let externs := st.referenced.toList.filter (fun n => !defined.contains n)
  { tags := st.tags, globals := st.globals.toList, funcs := st.funcs.toList, externs := externs,
    weakRefs := st.weakRefs.toList, toplevelAsm := st.toplevelAsm.toList, formats := st.formats.toList,
    aliases := st.aliases.toList, typedefs := st.typedefs.toList, memberTyNames := st.memberTyNames.toList }

/-- Semantic analysis of a translation unit: typed TU plus warnings. Fails with the first error
    (phase-1 interface, kept for the unit tests). -/
def analyze (tu : AST.TranslationUnit) : CResult (TUnit × Array Diag) := do
  let h := mkHooks defaultFuel
  let ((), st) ← (analyzeTU h tu).run {}
  if let some e := st.errors[0]? then throw e
  return (tunitOf st, st.warnings)

/-- Phase 2 entry point used by the driver (docs/PHASE2.md §Diagnostics): every external
    declaration is analysed with `recover`, so independent errors are all reported. Returns the
    typed TU and ALL diagnostics in order (errors and warnings, already filtered by `opts.warn`);
    the caller must not lower the TU if any diagnostic is an error. When there is no error the
    attribute post-pass (`Sema.Attr.applyAttrs`) and the TAST warning passes (`Sema.Lint.lintTU`,
    `Sema.LintFormat.lintFormats`) run. `.error` only for failures outside any declaration. -/
def analyzeDiags (ast : AST.TranslationUnit) (opts : LangOpts := {}) (srcFile : String := "") :
    CResult (TUnit × Array Diag) := do
  let h := mkHooks defaultFuel
  let body : SemaM Unit := do
    for ed in ast.decls do
      recover (analyzeExternal h ed) ()
      if (← get).opts.warn.fatalErrors && !(← get).errors.isEmpty then return
    recover finishTU ()
  let ((), st) ← body.run { opts := opts }
  let tu0 := { tunitOf st with srcFile := srcFile }
  if !st.errors.isEmpty then
    let lint := lintTU opts tu0
    return (tu0, lintSorted (st.warnings ++ lint))
  let (tu, st2) ← (applyAttrs ast tu0).run st
  let lint := lintTU opts tu ++ lintFormats opts tu
  return (tu, st2.warnings ++ lint)

end C23.Sema

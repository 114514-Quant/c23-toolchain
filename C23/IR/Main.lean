/-
  C23.IR.Main — LOCKED (Leader-owned): ties the lowering hooks and lowers a translation unit.
-/
import C23.IR.LowerExpr
import C23.IR.LowerStmt
import C23.IR.Builtins

namespace C23.IR
open C23.TAST

def mkHooks : Nat → LowerHooks
  | 0 => LowerHooks.exhausted
  | n + 1 =>
    { expr := fun e s => lowerExpr (mkHooks n) e s
      addr := fun e s => lowerAddr (mkHooks n) e s
      cond := fun e t f s => lowerCond (mkHooks n) e t f s
      stmt := fun st s => lowerStmt (mkHooks n) st s
      init := fun d t i s => lowerInit (mkHooks n) d t i s
      builtin := fun b a t l s => lowerBuiltin (mkHooks n) b a t l s }

/-- Phase 2: lowering with options (TLS, debug markers, attributes, file-scope asm). -/
def lowerTUWith (tu : TUnit) (opts : LangOpts := {}) : CResult Module := do
  let h := mkHooks 100000
  let tls : Std.HashSet String :=
    if opts.tls then tu.globals.foldl (fun acc g => if g.isThreadLocal then acc.insert g.name else acc) {}
    else {}
  let mut funcs : Array Func := #[]
  for f in tu.funcs do
    funcs := funcs.push (← lowerFunction h tu.tags f tls opts)
  let globals := tu.globals.toArray.map (lowerGlobal tu.tags (opts := opts))
  return { globals := globals, funcs := funcs, externs := tu.externs, weakRefs := tu.weakRefs,
           toplevelAsm := tu.toplevelAsm, aliases := tu.aliases, srcFile := tu.srcFile,
           dbgTags := if opts.debug then tu.tags else #[],
           -- ELEC-500 MAN121: typedef tables for DW_TAG_typedef (-g only)
           dbgTypedefs := if opts.debug then tu.typedefs else [],
           dbgMemberTyNames := if opts.debug then tu.memberTyNames else [] }

def lowerTU (tu : TUnit) : CResult Module := lowerTUWith tu {}

end C23.IR

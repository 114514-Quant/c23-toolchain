/-
  C23.Opt.Pipeline — the optimisation pipeline per level (phase 2, ELEC-500; docs/PHASE2.md §Optimisation).
  `-O0`: nothing. `-O1`: fold → CFG cleanup → SSA-based scalar optimisations (`Opt.SSA`) → fold.
  `-O2` (also `-O3`/`-Ofast`): module-level inlining (`Opt.Inline`) first, then per function fold →
  CFG → SSA → GVN/CSE (`Opt.GVN`) → loop optimisations (`Opt.Loop`) → SSA → CFG → fold.
  Every pass result is translation-validated: a function (or module, for inlining) is replaced by
  the pass output only if `IR.verifyFunc` / `IR.verifyModule` accepts it, otherwise the input is
  kept (a buggy pass can make code slower, never ill-formed IR).

  OWNER: task PH2-OPT-SSA (pipeline order and level mapping). The passes live in their own files
  (Opt/SSA.lean, Opt/GVN.lean, Opt/Loop.lean, Opt/Inline.lean), each owned by one task.
-/
import C23.Opt.Fold
import C23.Opt.CFG
import C23.Opt.SSA
import C23.Opt.GVN
import C23.Opt.Loop
import C23.Opt.Inline
import C23.IR.Verify

namespace C23.Opt
open C23.IR

/-- Keep `pass f` only if it verifies in module `m`. -/
def guarded (m : Module) (pass : Func → Func) (f : Func) : Func :=
  let f' := pass f
  match verifyFunc m f' with
  | .ok () => f'
  | .error _ => f

/-- Keep `pass m` only if the whole module verifies. -/
def guardedModule (pass : Module → Module) (m : Module) : Module :=
  let m' := pass m
  match verifyModule m' with
  | .ok () => m'
  | .error _ => m

def runPipeline (level : Nat) (m : Module) : Module :=
  if level == 0 then m
  else if level == 1 then
    { m with funcs := m.funcs.map (fun f =>
        let f1 := simplifyFunc (foldFunc f)
        foldFunc (guarded m ssaOptimize f1)) }
  else
    let m1 := guardedModule inlineModule m
    { m1 with funcs := m1.funcs.map (fun f =>
        let f1 := simplifyFunc (foldFunc f)
        let f2 := guarded m1 ssaOptimize f1
        let f3 := guarded m1 gvnOptimize f2
        let f4 := guarded m1 loopOptimize f3
        let f5 := guarded m1 ssaOptimize f4
        foldFunc (simplifyFunc f5)) }

end C23.Opt

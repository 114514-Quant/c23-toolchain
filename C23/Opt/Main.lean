/-
  C23.Opt.Main — LOCKED (Leader-owned): optimisation pipeline.
-/
import C23.Opt.Fold
import C23.Opt.CFG
import C23.Opt.Pipeline

namespace C23.Opt
open C23.IR

/-- `level = 0`: no optimisation; `1` and `≥ 2`: see `Opt.runPipeline` (Opt/Pipeline.lean, phase 2). -/
def optimize (level : Nat) (m : Module) : Module := runPipeline level m

end C23.Opt

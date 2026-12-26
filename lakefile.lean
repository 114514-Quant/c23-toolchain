import Lake
open Lake DSL

package «lean-c23» where
  leanOptions := #[⟨`autoImplicit, false⟩]

/-- The toolchain library (all of C23/, including proofs). -/
@[default_target]
lean_lib C23 where

/-- Unit test groups (Tests/Unit/*.lean). -/
@[default_target]
lean_lib Tests where

/-- Proof-obligation checks; built per task by scripts/verify_task.py (not a default target). -/
lean_lib Obligations where

@[default_target]
lean_exe c23cc where
  root := `Main

@[default_target]
lean_exe c23ar where
  root := `ArMain

@[default_target]
lean_exe «c23-unit» where
  root := `UnitMain

@[default_target]
lean_exe «c23-objdump» where
  root := `ObjdumpMain

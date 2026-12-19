-- LOCKED obligation check for W2-OPTFOLD (Leader-owned). Built only by verify_task.py --task W2-OPTFOLD.
import C23.Proofs.OptFold

example : C23.Obl.fold_sound := C23.Proofs.fold_sound
example : C23.Obl.fold_total_basic := C23.Proofs.fold_total_basic
example : C23.Obl.rewrite_sound := C23.Proofs.rewrite_sound

#print axioms C23.Proofs.fold_sound
#print axioms C23.Proofs.fold_total_basic
#print axioms C23.Proofs.rewrite_sound

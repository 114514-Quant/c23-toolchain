-- LOCKED obligation check for W2-SCONST (Leader-owned). Built only by verify_task.py --task W2-SCONST.
import C23.Proofs.SConst

example : C23.Obl.wrap_inRange := C23.Proofs.wrap_inRange
example : C23.Obl.wrap_id := C23.Proofs.wrap_id

#print axioms C23.Proofs.wrap_inRange
#print axioms C23.Proofs.wrap_id

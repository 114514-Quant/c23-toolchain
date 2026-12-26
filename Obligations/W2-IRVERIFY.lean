-- LOCKED obligation check for W2-IRVERIFY (Leader-owned). Built only by verify_task.py --task W2-IRVERIFY.
import C23.Proofs.IRVerify

example : C23.Obl.verify_targets := C23.Proofs.verify_targets
example : C23.Obl.verify_unique := C23.Proofs.verify_unique

#print axioms C23.Proofs.verify_targets
#print axioms C23.Proofs.verify_unique

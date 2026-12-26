-- LOCKED obligation check for W2-ELFREL (Leader-owned). Built only by verify_task.py --task W2-ELFREL.
import C23.Proofs.ElfRel

example : C23.Obl.le_roundtrip := C23.Proofs.le_roundtrip
example : C23.Obl.le_length := C23.Proofs.le_length

#print axioms C23.Proofs.le_roundtrip
#print axioms C23.Proofs.le_length

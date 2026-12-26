-- LOCKED obligation check for W2-LEX (Leader-owned). Built only by verify_task.py --task W2-LEX.
import C23.Proofs.Lex

example : C23.Obl.utf8_roundtrip := C23.Proofs.utf8_roundtrip
example : C23.Obl.utf8_length := C23.Proofs.utf8_length
example : C23.Obl.utf16_roundtrip := C23.Proofs.utf16_roundtrip

#print axioms C23.Proofs.utf8_roundtrip
#print axioms C23.Proofs.utf8_length
#print axioms C23.Proofs.utf16_roundtrip

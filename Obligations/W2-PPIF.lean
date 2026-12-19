-- LOCKED obligation check for W2-PPIF (Leader-owned). Built only by verify_task.py --task W2-PPIF.
import C23.Proofs.PPIf

example : C23.Obl.pp_add_bits := C23.Proofs.pp_add_bits
example : C23.Obl.pp_unsigned_contagious := C23.Proofs.pp_unsigned_contagious
example : C23.Obl.pp_div_zero := C23.Proofs.pp_div_zero
example : C23.Obl.pp_cmp_signed_int := C23.Proofs.pp_cmp_signed_int

#print axioms C23.Proofs.pp_add_bits
#print axioms C23.Proofs.pp_unsigned_contagious
#print axioms C23.Proofs.pp_div_zero
#print axioms C23.Proofs.pp_cmp_signed_int

-- LOCKED obligation check for W2-STYPES (Leader-owned). Built only by verify_task.py --task W2-STYPES.
import C23.Proofs.STypes

example : C23.Obl.promote_idem := C23.Proofs.promote_idem
example : C23.Obl.promote_small := C23.Proofs.promote_small
example : C23.Obl.promote_large_id := C23.Proofs.promote_large_id
example : C23.Obl.uac_comm := C23.Proofs.uac_comm
example : C23.Obl.uac_int_rank := C23.Proofs.uac_int_rank
example : C23.Obl.uac_float := C23.Proofs.uac_float
example : C23.Obl.uac_same_sign := C23.Proofs.uac_same_sign

#print axioms C23.Proofs.promote_idem
#print axioms C23.Proofs.promote_small
#print axioms C23.Proofs.promote_large_id
#print axioms C23.Proofs.uac_comm
#print axioms C23.Proofs.uac_int_rank
#print axioms C23.Proofs.uac_float
#print axioms C23.Proofs.uac_same_sign

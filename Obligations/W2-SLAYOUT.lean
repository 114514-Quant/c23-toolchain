-- LOCKED obligation check for W2-SLAYOUT (Leader-owned). Built only by verify_task.py --task W2-SLAYOUT.
import C23.Proofs.SLayout

example : C23.Obl.layout_aligned := C23.Proofs.layout_aligned
example : C23.Obl.layout_within := C23.Proofs.layout_within
example : C23.Obl.layout_disjoint := C23.Proofs.layout_disjoint
example : C23.Obl.layout_size_align := C23.Proofs.layout_size_align

#print axioms C23.Proofs.layout_aligned
#print axioms C23.Proofs.layout_within
#print axioms C23.Proofs.layout_disjoint
#print axioms C23.Proofs.layout_size_align

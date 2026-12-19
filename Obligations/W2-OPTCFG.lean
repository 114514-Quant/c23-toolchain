-- LOCKED obligation check for W2-OPTCFG (Leader-owned). Built only by verify_task.py --task W2-OPTCFG.
import C23.Proofs.OptCFG

example : C23.Obl.cfg_targets := C23.Proofs.cfg_targets
example : C23.Obl.cfg_entry := C23.Proofs.cfg_entry

#print axioms C23.Proofs.cfg_targets
#print axioms C23.Proofs.cfg_entry

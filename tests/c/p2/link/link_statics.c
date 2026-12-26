// FEATURES: lang.decl.storage-static lang.prog.multi-file
// FILES: aux/link_statics_a.c
// Same-named static (local) symbols in two objects must stay private to their
// object: the linker keeps locals per input file and never merges them.
static int state = 10;
static int step(void) { state += 2; return state; }
extern int other_state(void);
int main(void) {
  int a = step();          // 12
  int b = other_state();   // 101 (the other object's `state`)
  if (a != 12 || b != 101) return 1;
  if (step() != 14) return 2;
  if (other_state() != 103) return 3;
  return 0;
}

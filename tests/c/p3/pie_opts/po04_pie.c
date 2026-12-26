// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -pie
// FILES: aux/elffacts.c
// ORACLE: none
// -pie alone implies -fPIE for the same invocation, like GCC: a static PIE
extern void report(void);
int main(void) {
  report();
  return 0;
}

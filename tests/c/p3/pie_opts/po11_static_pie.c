// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -static-pie
// FILES: aux/elffacts.c
// ORACLE: none
// -static-pie is an alias for -pie -fPIE: a static PIE
extern void report(void);
int main(void) {
  report();
  return 0;
}

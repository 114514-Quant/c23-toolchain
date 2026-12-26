// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -fPIE -pie
// FILES: aux/elffacts.c
// ORACLE: none
// -fPIE -pie: a static PIE (ET_DYN, no PT_INTERP, no DT_NEEDED)
extern void report(void);
int main(void) {
  report();
  return 0;
}

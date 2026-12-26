// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -fPIE -pie -O2
// FILES: aux/elffacts.c
// ORACLE: none
// -fPIE -pie at -O2: same ELF facts as without optimization
extern void report(void);
int main(void) {
  report();
  return 0;
}

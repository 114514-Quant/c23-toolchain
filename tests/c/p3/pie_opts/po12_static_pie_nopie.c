// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -static-pie -no-pie
// FILES: aux/elffacts.c
// ORACLE: none
// -static-pie -no-pie: -no-pie undoes only the link part, the -fPIE code generation stays
extern void report(void);
int main(void) {
  report();
  return 0;
}

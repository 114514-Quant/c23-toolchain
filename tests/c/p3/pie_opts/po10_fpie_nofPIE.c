// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -fPIE -fno-PIE
// FILES: aux/elffacts.c
// ORACLE: none
// -fno-PIE (capital spelling) behaves exactly like -fno-pie
extern void report(void);
int main(void) {
  report();
  return 0;
}

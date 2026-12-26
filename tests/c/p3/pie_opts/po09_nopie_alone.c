// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -no-pie
// FILES: aux/elffacts.c
// ORACLE: none
// -no-pie alone is accepted silently and changes nothing (the default is already a non-PIE static ET_EXEC)
extern void report(void);
int main(void) {
  report();
  return 0;
}

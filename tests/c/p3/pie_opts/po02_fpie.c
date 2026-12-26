// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -fPIE
// FILES: aux/elffacts.c
// ORACLE: none
// -fPIE alone: PIE code generation and macros, but the link stays a static ET_EXEC (c23cc always links statically)
extern void report(void);
int main(void) {
  report();
  return 0;
}

// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -fno-pie -fPIE
// FILES: aux/elffacts.c
// ORACLE: none
// -fno-pie then -fPIE: the last -f... option wins, PIE code generation is back (link still ET_EXEC)
extern void report(void);
int main(void) {
  report();
  return 0;
}

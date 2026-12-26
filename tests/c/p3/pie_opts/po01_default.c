// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: 
// FILES: aux/elffacts.c
// ORACLE: none
// no PIE flags: a plain static ET_EXEC with no PT_INTERP and no DT_NEEDED, and no __PIE__/__PIC__ macros
extern void report(void);
int main(void) {
  report();
  return 0;
}

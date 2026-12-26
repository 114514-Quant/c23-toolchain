// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -no-pie -pie
// FILES: aux/elffacts.c
// ORACLE: none
// -no-pie then -pie: the last of -pie/-no-pie wins, a static PIE
extern void report(void);
int main(void) {
  report();
  return 0;
}

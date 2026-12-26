// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -pie -no-pie
// FILES: aux/elffacts.c
// ORACLE: none
// -pie -no-pie: the last of -pie/-no-pie wins, the link is a plain static ET_EXEC
extern void report(void);
int main(void) {
  report();
  return 0;
}

// FEATURES: lang.prog.multi-file lang.prog.smoke
// MODE: run
// CFLAGS: -fPIE -fno-pie
// FILES: aux/elffacts.c
// ORACLE: none
// -fPIE -fno-pie: the last -f... option wins; the PIE macros are gone but the __PIC__ macros stay
extern void report(void);
int main(void) {
  report();
  return 0;
}

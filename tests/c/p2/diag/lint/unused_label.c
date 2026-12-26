// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall
// DIAG: label 'unused_lbl' defined but not used \[-Wunused-label\]
int main(void) {
  unused_lbl:
  return 0;
}

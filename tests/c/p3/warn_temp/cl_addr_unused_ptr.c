// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: unused variable 'q' \[-Wunused-variable\]
// NODIAG: \.Lcl
// A user pointer that is set to the address of a compound literal and never
// read is still reported — but only the user variable, never '.Lcl'.
int main(void) {
  int (*q)[2] = &(int[]){1, 2};
  (void)0;
  return 0;
}

// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall -Wextra
// DIAG: unused variable 'q' \[-Wunused-variable\]
// NODIAG: \.Lcl
// A user pointer set to the address of a compound literal and never read is
// still reported - but only the user variable, never the '.Lcl' object.
int main(void) { int (*q)[2] = &(int[]){1, 2}; return 0; }

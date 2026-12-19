// FEATURES: lang.diag.qualifier lang.type.qualifiers lang.type.pointer-conv
// ORACLE: any
// MODE: compile
// DIAG: warning: assignment discards 'const' qualifier from pointer target type \[-Wdiscarded-qualifiers\]
int main(void) {
  const char *cp = "x";
  char *q = 0;
  q = cp;      /* warning: assignment discards const */
  return 0;
}

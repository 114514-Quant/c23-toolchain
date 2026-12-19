// FEATURES: lang.diag.qualifier lang.type.qualifiers lang.type.pointer-conv lang.diag.werror
// ORACLE: any
// MODE: compile-fail
// CFLAGS: -Werror
// DIAG: error: initialization discards 'const' qualifier from pointer target type \[-Werror=discarded-qualifiers\]
int main(void) {
  const char *cp = "x";
  char *q = cp;
  return 0;
}

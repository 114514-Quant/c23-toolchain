// FEATURES: lang.diag.qualifier lang.type.qualifiers lang.type.pointer-conv
// ORACLE: any
// MODE: compile
// DIAG: warning: passing argument 1 of 'f' discards 'const' qualifier from pointer target type \[-Wdiscarded-qualifiers\]
void f(char *p);
int main(void) {
  const char *cp = "x";
  f(cp);       /* warning: passing discards const */
  return 0;
}

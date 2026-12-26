// FEATURES: lang.diag.qualifier lang.type.qualifiers lang.type.pointer-conv
// ORACLE: any
// MODE: compile
// DIAG: warning: return discards 'const' qualifier from pointer target type \[-Wdiscarded-qualifiers\]
const char *g(void) { return "x"; }
char *h(void) {
  return g();      /* warning: return discards const */
}
int main(void) { return 0; }

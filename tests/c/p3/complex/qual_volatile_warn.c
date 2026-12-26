// FEATURES: lang.diag.qualifier lang.type.qualifiers lang.type.pointer-conv
// ORACLE: any
// MODE: compile
// DIAG: warning: initialization discards 'volatile' qualifier from pointer target type \[-Wdiscarded-qualifiers\]
int main(void) {
  volatile int v = 0;
  int *r = &v;      /* warning: discards volatile */
  return 0;
}

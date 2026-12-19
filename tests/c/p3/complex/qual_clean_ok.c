// FEATURES: lang.diag.qualifier lang.type.qualifiers lang.type.pointer-conv
// ORACLE: any
// MODE: compile
// NODIAG: discards
int main(void) {
  const char *cp = "x";
  const char *q = cp;    /* no qualifier discarded */
  char *r = 0;
  const char *s = r;     /* adding qualifiers is fine */
  return q == s ? 0 : 1;
}

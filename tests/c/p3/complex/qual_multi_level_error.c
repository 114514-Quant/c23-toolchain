// FEATURES: lang.diag.qualifier lang.type.qualifiers lang.type.pointer-conv lang.diag.type-mismatch
// ORACLE: any
// MODE: compile-fail
// DIAG: error:
int main(void) {
  const char *cp = "x";
  char **pp = &cp;   /* error: char ** from const char ** is NOT a qualifier
                        discard at one level; incompatible pointer types */
  return 0;
}

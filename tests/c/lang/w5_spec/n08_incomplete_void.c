// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// ORACLE: clang
// C23 6.7p7: an identifier with no linkage shall not have incomplete type; void is incomplete (6.2.5p19)
int main(void) {
  void v; /* object of incomplete type */
  return v;
}

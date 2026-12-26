// FEATURES: lang.diag.incomplete-type
// MODE: compile-fail
// ORACLE: clang
// C23 6.7p7: an identifier with no linkage shall not have incomplete type
int main(void) {
  struct S s; /* S never completed */
  return 0;
}

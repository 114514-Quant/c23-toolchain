// FEATURES: lang.type.qualifiers
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.3p4: restrict shall be used only for objects of pointer type
int main(void) {
  int restrict x = 1; /* restrict on a non-pointer object */
  return x;
}

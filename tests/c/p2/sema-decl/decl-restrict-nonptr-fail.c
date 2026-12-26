// FEATURES: lang.type.qualifiers
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.3p4: restrict on a non-pointer object (block scope variant).
int main(void) {
  char restrict c = 1;
  return c;
}

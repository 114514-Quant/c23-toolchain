// FEATURES: lang.type.qualifiers
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.3p7: an attempt to modify an object defined with a const-qualified type
int main(void) {
  const int c = 1;
  c = 2; /* modification of a const object */
  return c;
}

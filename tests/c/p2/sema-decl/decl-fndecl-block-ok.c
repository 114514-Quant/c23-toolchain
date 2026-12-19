// FEATURES: lang.decl.function-declarator
// ORACLE: gcc
// A block-scope function declaration without storage class is valid.
int g(int x) { return x * 3; }
int main(void) {
  int g(int);
  return g(7) - 21;
}

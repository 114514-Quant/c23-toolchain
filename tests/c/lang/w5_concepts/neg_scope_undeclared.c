// FEATURES: lang.diag.undeclared
// MODE: compile-fail
// 6.2.1p8 - the block scope of an identifier ends at the closing brace;
// the name is not visible outside the block
int main(void) {
  {
    int x = 1;
  }
  return x;
}

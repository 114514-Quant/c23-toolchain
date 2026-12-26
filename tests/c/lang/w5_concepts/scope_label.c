// FEATURES: lang.stmt.goto
// MODE: run
// 6.2.3 - a label name is in a different name space from ordinary identifiers
int main(void) {
  int x = 1;
  goto x;
  return 1;
x:
  return x == 1 ? 0 : 1;
}

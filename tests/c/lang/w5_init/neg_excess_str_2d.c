// FEATURES: lang.init.string-array
// MODE: compile-fail
// ORACLE: gcc
// C23 6.7.10p3: more initializers than array elements; char[2][4] takes two.
int main(void) {
  char a[2][4] = {"ab", "cd", "ef"};
  return a[0][0];
}

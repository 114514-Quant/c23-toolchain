// FEATURES: lang.stmt.compound-scope
// MODE: run
// 6.2.1p4 - the scope of a for-loop declared variable is the for statement
int main(void) {
  int sum = 0;
  for (int i = 1; i <= 4; i++) {
    sum += i;
  }
  return sum == 10 ? 0 : 1;
}

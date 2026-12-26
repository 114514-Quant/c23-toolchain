// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: \.Lcl
// NODIAG: unused
// The compound literal's initializer stores count as reads of the user
// expressions they store: 'a' and 'b' must not be reported unused.
int f(int a, int b) {
  int s = 0;
  int *p = (int[]){a, b};
  for (int i = 0; i < 2; i++) s += p[i];
  return s;
}
int main(void) { return f(3, 4) - 7; }

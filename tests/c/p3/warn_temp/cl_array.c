// FEATURES: lang.diag.warning lang.diag.unused lang.diag.wall
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: \.Lcl
// Block-scope array compound literal passed to a function.
int sum(const int *a, int n) {
  int s = 0;
  for (int i = 0; i < n; i++) s += a[i];
  return s;
}
int f(void) { return sum((int[]){1, 2, 3}, 3); }
int main(void) { return f() - 6; }

// FEATURES: lang.stmt.labels-c23 lang.std.c23-mode
// C23 6.8.1: any label (including case/default) may precede a declaration.
// GCC 13 -std=c2x accepts declarations after case and default labels, and
// after a run of stacked labels; the declared objects are usable.
// MODE: compile
// CFLAGS: -std=c2x
int f(int x) {
  switch (x) {
    case 0: int a = 1; x += a; break;
    case 1:
    case 2: {
      int b = 2;
      x += b;
      break;
    }
    default: int c = 3; x += c; break;
  }
  return x;
}
int main(void) { return f(1) - 3; }

// FEATURES: lang.stmt.labels-c23 lang.std.c23-mode
// C23 6.8.1: a label (including case/default) may precede a declaration.
// GCC 13 -std=c2x accepts this; c23cc currently hard-errors
// "expected expression (at 'int')" in every mode.
// CFLAGS: -std=c2x
// MODE: compile
int main(void) {
  switch (1) {
    case 1: int x = 1; return x - 1;
    default: break;
  }
  goto end;
  end: int y = 2;
  return y - 2;
}

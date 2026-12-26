// FEATURES: lang.diag.uninitialized
// MODE: compile
// CFLAGS: -Wall -Wextra
// NODIAG: -Wmaybe-uninitialized
// liolib.c read_line pattern: the loop bound is a folded sizeof expression and
// the first conjunct (i = 0 < bound) is true on the first evaluation, so the
// assignment to c in the second conjunct is definite before the do-while
// condition reads c.
int getc(void *f);
int read_line(void *f) {
  int c;
  do {
    int i = 0;
    while (i < ((int)(16 * sizeof(void *) * sizeof(double))) && (c = getc(f)) != -1)
      i++;
  } while (c != -1);
  return c;
}
int main(void) { return read_line(0); }

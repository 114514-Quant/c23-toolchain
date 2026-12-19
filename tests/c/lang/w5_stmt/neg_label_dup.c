// FEATURES: lang.stmt.goto
// MODE: compile-fail
/* C23 6.8.2p3: a label identifier shall be defined only once in a
   function. */
int f(void) {
  int n = 0;
again:
  n++;
  if (n < 2)
    goto again;
again: /* duplicate label */
  return n;
}
int main(void) { return f(); }

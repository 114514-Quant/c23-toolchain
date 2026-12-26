// FEATURES: lang.stmt.switch
// MODE: compile-fail
/* C23 6.8.2 (labeled statements): a case label shall appear only in or as a
   switch statement body. */
int f(int x) {
  if (x)
    case 1: x = 2; /* case label outside any switch */
  return x;
}
int main(void) { return f(0); }

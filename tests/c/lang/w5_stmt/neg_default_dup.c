// FEATURES: lang.stmt.switch
// MODE: compile-fail
/* C23 6.8.5.3p4: there shall be at most one default label in a switch. */
int f(int x) {
  switch (x) {
  case 1:
    return 1;
  default:
    return 2;
  default: /* a second default label */
    return 3;
  }
}
int main(void) { return f(0); }

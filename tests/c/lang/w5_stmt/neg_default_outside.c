// FEATURES: lang.stmt.switch
// MODE: compile-fail
/* C23 6.8.2 (labeled statements): a default label shall appear only in or
   as a switch statement body. */
void f(void) {
  default: ; /* default label outside any switch */
}
int main(void) { f(); return 0; }

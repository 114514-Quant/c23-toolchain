// FEATURES: lang.stmt.return
// MODE: compile-fail
/* C23 6.8.7.5 (return): a return with an expression shall not appear in a
   function whose return type is void. */
void f(void) {
  return 1; /* void function returns a value */
}
int main(void) { f(); return 0; }

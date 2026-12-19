// FEATURES: lang.stmt.return
// MODE: compile-fail
/* C23 6.8.7.5 (return): a return without a value shall only appear in a
   function whose return type is void. */
int f(void) {
  return; /* non-void function returns no value */
}
int main(void) { return f(); }

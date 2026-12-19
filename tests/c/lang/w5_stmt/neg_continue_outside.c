// FEATURES: lang.diag.break-outside
// MODE: compile-fail
/* C23 6.8.7 (continue statement): a continue shall appear only in or as a
   loop body; here it is at function scope. */
int main(void) {
  continue; /* constraint violation, not undefined behavior */
  return 0;
}

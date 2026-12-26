// FEATURES: lang.diag.goto-label
// MODE: compile-fail
/* C23 6.8.7.2 (goto): the identifier shall name a label somewhere in the
   enclosing function; "missing" is never defined. */
int main(void) {
  goto missing; /* undefined label: constraint violation */
  return 0;
}

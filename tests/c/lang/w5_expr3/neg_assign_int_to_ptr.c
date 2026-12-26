// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
/* violates 6.5.16.1p2: the right operand of a simple assignment to a pointer
   must be a null pointer constant, a void pointer, or a compatible pointer type */
int main(void) {
  int *p;
  p = 1;
  return 0;
}

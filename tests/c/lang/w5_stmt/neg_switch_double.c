// FEATURES: lang.stmt.switch
// MODE: compile-fail
/* C23 6.8.5.3 (switch statement): the controlling expression shall have
   integer type; double is not an integer type. */
int f(double d) {
  switch (d) { /* double controlling expression */
  case 1:
    return 1;
  default:
    return 0;
  }
}
int main(void) { return f(1.5); }

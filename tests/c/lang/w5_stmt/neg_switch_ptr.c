// FEATURES: lang.stmt.switch
// MODE: compile-fail
/* C23 6.8.5.3 (switch statement): the controlling expression shall have
   integer type; a pointer is not an integer type. */
int f(const char *p) {
  switch (p) { /* pointer controlling expression */
  case 0:
    return 1;
  default:
    return 0;
  }
}
int main(void) { return f(0); }

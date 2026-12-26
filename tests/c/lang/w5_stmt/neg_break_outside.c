// FEATURES: lang.diag.break-outside
// MODE: compile-fail
/* C23 6.8.7 (break statement): a break shall appear only in or as a loop
   body or switch body; here it is at function scope. */
int main(void) {
  break; /* constraint violation, not undefined behavior */
  return 0;
}

// FEATURES: lang.gnu.attribute
// MODE: compile-fail
// ORACLE: gcc
// DIAG: cleanup argument not a function
// The cleanup argument must name a function; an object is an error.
void *obj;
int main(void) {
  int v __attribute__((cleanup(obj))) = 0;
  return 0;
}

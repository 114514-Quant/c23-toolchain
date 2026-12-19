// FEATURES: lang.stmt.labels-c23 lang.std.c11-mode
// Before C23 a label followed by a declaration is rejected; GCC 13 and
// clang 15 both reject under -std=c11 -pedantic-errors (pedwarn -> error).
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
int main(void) {
  switch (1) {
    case 1: int x = 1; return x - 1;
    default: break;
  }
  return 0;
}

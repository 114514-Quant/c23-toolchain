// FEATURES: lang.diag.uninitialized lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// NODIAG: uninitialized
// An object with the _Atomic qualifier is never reported (conservative:
// atomic loads may race with other threads that initialize the object).
// Note: `_Atomic int x;` is lowered with the qualifier stripped (Sema accepts
// _Atomic syntactically), so the qualifier is only visible on a declarator
// like `int * _Atomic p`; that form is what this test exercises.
int f(void) {
  int g;
  int * _Atomic p = &g;
  return (int)(p != 0);
}
int main(void) { return f() == 0; }

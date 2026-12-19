// FEATURES: lang.decl.thread-local
// MODE: compile-fail
// ORACLE: clang
// C23 6.7.1p5: a block-scope thread_local declaration shall include static or extern
int main(void) {
  _Thread_local int t = 1; /* constraint violation: no static/extern */
  return t - 1;
}

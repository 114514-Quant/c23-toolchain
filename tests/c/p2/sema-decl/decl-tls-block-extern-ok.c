// FEATURES: lang.decl.thread-local
// MODE: compile
// ORACLE: any
// _Thread_local extern at block scope is a valid declaration (C23 6.7.1p5).
int main(void) {
  extern _Thread_local int t;
  return 0;
}

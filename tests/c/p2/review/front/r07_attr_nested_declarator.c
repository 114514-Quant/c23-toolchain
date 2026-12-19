// FEATURES: lang.decl.attributes lang.decl.func-ptr
// GCC attribute in a nested (parenthesized) declarator, before the '*':
// `int (__attribute__((noreturn)) *fp)(void);` is accepted by GCC and
// clang in all modes; c23cc fails with "expected declaration specifiers".
// MODE: compile
int (__attribute__((noreturn)) *fp)(void);
int main(void) {
  (void)fp;
  return 0;
}

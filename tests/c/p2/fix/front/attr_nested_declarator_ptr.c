// FEATURES: lang.decl.attributes lang.decl.func-ptr
// GNU attribute before the '*' of a nested (parenthesized) declarator is
// accepted by GCC 13 and clang 15 in all modes; the attribute appertains
// to the declared entity.
// MODE: compile
int (__attribute__((noreturn)) fptr)(void);
int (*(__attribute__((unused)) gptr))(void);
int main(void) { return 0; }

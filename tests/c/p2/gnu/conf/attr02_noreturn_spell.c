// FEATURES: lang.gnu.attr-noreturn lang.gnu.attribute
// MODE: compile
// All spellings of the noreturn attribute are accepted.
__attribute__((__noreturn__)) void a(void);
void b(void) __attribute__((noreturn));
_Noreturn void c(void);
static __attribute__((noreturn)) void d(int x) { __builtin_unreachable(); }
int main(void) { (void)d; return 0; }

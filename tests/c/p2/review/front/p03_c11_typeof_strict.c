// FEATURES: lang.decl.typeof lang.std.gnu-ext-pre23
// typeof is a GNU extension before C23: GCC 13 and clang 15 both reject it
// under -std=c11 -pedantic-errors.
// CFLAGS: -std=c11 -pedantic-errors
// MODE: compile-fail
typeof(int) x = 1;

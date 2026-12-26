// FEATURES: lang.std.c23-kw-as-ident lang.std.c11-mode
// In C11 bool/true/false/static_assert/alignas/... are ordinary
// identifiers; only in C23 do they become keywords.
// CFLAGS: -std=c11
// MODE: compile
int bool = 1, true = 2, static_assert = 3;
int main(void) { return bool + true + static_assert - 6; }

// r05: behavior pin — `-w` suppresses even `-pedantic-errors`-promoted
// diagnostics, matching gcc 13 (verified on gcc 13.3: `int x = {};` compiles
// with `-std=c11 -w -pedantic-errors`, exit 0). c23cc currently behaves the
// same way, so this test pins that behavior: it must COMPILE.
// Not validated by the clang-15 oracle (clang rejects `int x = {};` even in
// c2x mode); gcc 13 is the reference here.
// FEATURES: lang.std.c11-mode lang.std.strict-ansi
// MODE: compile
// CFLAGS: -std=c11 -w -pedantic-errors
// ORACLE: none
int main(void) {
	int x = {};
	return x;
}

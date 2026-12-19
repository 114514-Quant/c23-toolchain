// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.4 - a backslash not followed by a newline is not a token
int main(void) { \ return 0; }

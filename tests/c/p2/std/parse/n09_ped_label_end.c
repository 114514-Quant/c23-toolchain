// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// FEATURES: lang.std.pedantic-c23
// DIAG: label at the end
int main(void) {
  goto done;
done:
}

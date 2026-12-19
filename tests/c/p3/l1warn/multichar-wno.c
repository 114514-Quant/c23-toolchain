// FEATURES: lang.diag.wno lang.diag.warning
// MODE: compile
// CFLAGS: -Wno-multichar
// NODIAG: warning:
// -Wno-multichar silences the multi-character character constant warning.
int main(void) {
  return 'ab';
}

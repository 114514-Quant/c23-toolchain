// FEATURES: lang.diag.warning
// MODE: compile
// DIAG: warning: multi-character character constant .*-Wmultichar
// -Wmultichar is on by default: a plain multi-character character constant warns.
int main(void) {
  return 'ab';
}

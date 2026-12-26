// FEATURES: lang.gnu.attribute
// MODE: compile
// ORACLE: gcc
// DIAG: warning: 'cleanup' attribute ignored .*-Wattributes
// `cleanup` on a file-scope object is ignored with a -Wattributes warning.
void note(int *p) { *p = 0; }
int g __attribute__((cleanup(note)));
int main(void) { return 0; }

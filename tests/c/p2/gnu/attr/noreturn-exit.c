// FEATURES: lang.gnu.attr-noreturn lang.gnu.attribute
// MODE: run
// EXIT: 3
#include <stdlib.h>
__attribute__((noreturn)) void die(int c) { exit(c); }
int main(void) { die(3); return 0; }

// FEATURES: libc.stdbool.bool libc.stdbool.true libc.stdbool.false libc.stdbool.__bool_true_false_are_defined lang.type.bool
// MODE: run
#include <stdbool.h>

int main(void) {
  if (__bool_true_false_are_defined != 1) return 1;
  if (true != 1) return 2;
  if (false != 0) return 3;
  if (!true) return 4;
  if (false) return 5;
  if (sizeof(bool) != 1) return 6;
  /* bool stores only 0 and 1. */
  bool b = 2;
  if (b != 1) return 7;
  b = 100;
  if (b != 1) return 8;
  b = 0;
  if (b != false) return 9;
  /* bool in conditions and as the result of relational operators. */
  int x = 3;
  bool big = x > 2;
  if (!big) return 10;
  if (_Generic(big, bool: 1, default: 0) != 1) return 11;
  if (_Generic(1 > 0, int: 1, default: 0) != 1) return 12; /* relational ops yield int */
  /* true/false have type bool in C23. */
  if (_Generic(true, bool: 1, default: 0) != 1) return 13;
  if (_Generic(false, bool: 1, default: 0) != 1) return 14;
  return 0;
}

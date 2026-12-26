// FEATURES: libc.stdbool.bool libc.stdbool.true libc.stdbool.false libc.stdbool.__bool_true_false_are_defined
// MODE: run
// C23 7.18: <stdbool.h>
// C23 7.18: <stdbool.h> — bool/true/false are keywords in C23; the header
// keeps the macros for C17 code.
#include <stdbool.h>

int main(void) {
  bool b = true;
  bool c = false;
  if (b != 1) return 1;
  if (c != 0) return 2;
  if (sizeof(bool) != 1) return 3;
  if (sizeof(true) != 1) return 4; /* true has type bool in C23 */
  if (true + true != 2) return 5;
  if (!false != true) return 6;
  if (__bool_true_false_are_defined != 1) return 7;
  bool arr[3] = {true, false, true};
  if (arr[0] != 1 || arr[1] != 0 || arr[2] != 1) return 8;
  /* _Generic distinguishes bool from char/int. */
  if (_Generic(b, _Bool: 1, default: 0) != 1) return 9;
  if (_Generic(true, _Bool: 1, default: 0) != 1) return 10;
  return 0;
}

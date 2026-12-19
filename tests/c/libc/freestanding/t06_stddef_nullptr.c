// FEATURES: libc.stddef.nullptr_t lang.type.nullptr-t lang.type.pointer-conv
// MODE: run
// ORACLE: none
/* nullptr_t needs C23 `typeof`/`nullptr`, which Lean's bundled clang 15 lacks;
   the guard skips the body there.  Verified by hand: nullptr_t is the type of
   nullptr, a 8-byte null pointer type; nullptr compares equal to any null
   pointer and to 0. */
#include <stddef.h>

#if defined(__c23cc__) || !defined(__clang__) || __clang_major__ >= 16
static int test_body(void) {
  nullptr_t np = nullptr;
  int *p = nullptr;
  void *v = nullptr;
  if (np != nullptr) return 1;
  if (p != NULL) return 2;
  if (v != (void *)0) return 3;
  if (nullptr != nullptr) return 4;
  if (nullptr == 0 ? 0 : 1) return 5; /* nullptr is a null pointer constant */
  if (sizeof(nullptr_t) != 8) return 6;
  if (_Generic(nullptr, nullptr_t: 1, default: 0) != 1) return 7;
  if (!nullptr != 1) return 8;
  return 0;
}
#else
static int test_body(void) { return 0; }
#endif

int main(void) { return test_body(); }

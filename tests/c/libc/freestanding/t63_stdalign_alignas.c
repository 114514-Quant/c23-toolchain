// FEATURES: libc.stdalign.__alignas_is_defined_or_keywords lang.decl.alignas
// MODE: run
#include <stdalign.h>
#include <stdint.h>

struct Over { char c; alignas(16) char big[16]; };

int main(void) {
  /* alignas raises the alignment of objects. */
  static alignas(16) char buf[16];
  if (((uintptr_t)&buf[0]) % 16 != 0) return 1;
  static alignas(64) char big[64];
  if (((uintptr_t)&big[0]) % 64 != 0) return 2;
  if (alignof(struct Over) != 16) return 3;
  struct Over o;
  if (((uintptr_t)&o.big[0]) % 16 != 0) return 4;
  /* alignas with a type: alignas(int) means alignment of int. */
  static alignas(int) char ai[4];
  if (((uintptr_t)&ai[0]) % 4 != 0) return 5;
  /* Alignment is a multiple of the natural alignment. */
  if (alignof(struct Over) % alignof(char) != 0) return 6;
  /* alignas on automatic objects too. */
  alignas(32) char auto_buf[32];
  if (((uintptr_t)&auto_buf[0]) % 32 != 0) return 7;
  return 0;
}

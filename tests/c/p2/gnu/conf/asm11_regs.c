// FEATURES: lang.gnu.asm-constraints
// MODE: run
#include <stdio.h>
int main(void) {
  /* specific-register constraints a/d/S/D/c */
  long a = 6, b = 7, s = 0;
  __asm__ ("addq %2, %0" : "=a"(s) : "0"(a), "r"(b));
  const char *src = "hello";
  char dst[8] = { 0 };
  void *si = (void *)src, *di = (void *)dst;
  long cnt = 5;
  __asm__ volatile ("rep movsb" : "+S"(si), "+D"(di), "+c"(cnt) :: "memory");
  long sh = 0;
  __asm__ ("shlq %b1, %0" : "=r"(sh) : "c"(4L), "0"(1L));
  printf("%ld %s %ld\n", s, dst, sh);
  return 0;
}

// FEATURES: libc.uchar.mbrtoc32
// MODE: run
// EXIT: 0
// ORACLE: none
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char32_t c32 = 0;
  size_t r;
  /* ASCII */
  r = mbrtoc32(&c32, "A", 1, &ps);
  if (r != 1 || c32 != 0x41) return 1;
  /* U+00E9 = C3 A9 */
  r = mbrtoc32(&c32, "\xc3\xa9", 2, &ps);
  if (r != 2 || c32 != 0xe9) return 2;
  /* U+20AC = E2 82 AC */
  r = mbrtoc32(&c32, "\xe2\x82\xac", 3, &ps);
  if (r != 3 || c32 != 0x20ac) return 3;
  /* U+1F600 = F0 9F 98 80 */
  r = mbrtoc32(&c32, "\xf0\x9f\x98\x80", 4, &ps);
  if (r != 4 || c32 != 0x1f600) return 4;
  return 0;
}

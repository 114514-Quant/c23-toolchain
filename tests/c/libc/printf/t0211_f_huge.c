/* %f of 1e300: exact 308-character expansion (verified against glibc) */
// FEATURES: libc.stdio.snprintf
// MODE: run
// EXIT: 0
#include <stdio.h>

static int eq(const char *a, const char *b) {
  for (; *a && *a == *b; a++, b++)
    ;
  return *a == *b;
}

int main(void) {
  char b[512];
  int r;
  r = snprintf(b, sizeof b, "%f", 1e300);
  if (r != 308) return 1;
  if (!eq(b,
          "1000000000000000052504760255204420248704468581108159154915854115511802457988908195786371375080447864043704443832883878176942523235360430575644792184786706982848387200926575803737830233794788090059368953234970799945081119038967640880074652742780142494579258788820056842838115669472196386865459400540160.000000"))
    return 2;
  return 0;
}

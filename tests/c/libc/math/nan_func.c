// EXIT: 0
// FEATURES: libc.math.nan libc.math.nanf libc.math.nanl
#include <math.h>
int main(void) {
  if (!isnan(nan(""))) return 1;
  if (!isnan(nanf(""))) return 2;
  if (!isnan(nanl(""))) return 3;
  if (nan("") == nan("")) return 2;
  return 0;
}

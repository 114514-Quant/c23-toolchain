// FEATURES: lang.type.float-arith libc.fenv.fesetround lang.opt.o2 lang.opt.ssa
// FP arithmetic must follow the CURRENT rounding mode: results of the same
// expression under different modes must differ, and the optimizer must not
// constant-fold or CSE across fesetround.
#include <stdio.h>
extern int fesetround(int);
#define FE_TONEAREST 0x0000
#define FE_DOWNWARD 0x0400
#define FE_UPWARD 0x0800
#define FE_TOWARDZERO 0x0c00
static unsigned long long ubits(double d) {
  return *(unsigned long long *)&d;
}
static volatile double one = 1.0, three = 3.0;
static volatile double a = 0.1, b = 0.2;
int main(void) {
  int modes[4] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
  const char *mn[4] = {"nearest", "down", "up", "zero"};
  for (int i = 0; i < 4; i++) {
    fesetround(modes[i]);
    double q = one / three;
    double s = a + b;
    float f = (float)16777217.0;   /* 2^24+1: ties-to-even vs upward differ */
    printf("%s q=%016llx s=%016llx f=%08x\n", mn[i], ubits(q), ubits(s),
           *(unsigned int *)&f);
  }
  return 0;
}

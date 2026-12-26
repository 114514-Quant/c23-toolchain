// FEATURES: lang.expr.arith
// ORACLE: gcc
#define FOUR(a) a a a a
#define STEP x = x * 3U + 1U;
int main(void) {
  volatile unsigned x = 7;
  FOUR(FOUR(FOUR(FOUR(FOUR(STEP)))))
  unsigned check = 7;
  for (int i = 0; i < 1024; i++) check = check * 3U + 1U;
  return check != x;
}

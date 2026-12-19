// FEATURES: lang.func.float-args lang.type.float-arith lang.type.double-arith
// MODE: run
// float/double/long double arguments and return values
#include <stdio.h>

float addf(float a, float b) { return a + b; }
double addd(double a, double b) { return a + b; }
long double addl(long double a, long double b) { return a + b; }
float idf(float x) { return x; }
double idd(double x) { return x; }
long double idl(long double x) { return x; }
int cmpf(float a, int b) { return a < b; }

int main(void) {
  printf("%d\n", (int)(addf(1.5f, 2.5f) == 4.0f));
  printf("%d\n", (int)(addd(1.5, 2.25) == 3.75));
  printf("%d\n", (int)(addl(1.5L, 2.5L) == 4.0L));
  printf("%d\n", (int)(idf(0.5f) == 0.5f));
  printf("%d\n", (int)(idd(0.25) == 0.25));
  printf("%d\n", (int)(idl(0.75L) == 0.75L));
  printf("%d\n", (int)(addf(1.0f, 1) == 2.0f)); /* int arg converts to float */
  printf("%d\n", (int)(addd(1, 0.5) == 1.5));
  printf("%d\n", cmpf(1.5f, 2));
  printf("%d\n", cmpf(2.5f, 2));
  /* many float args */
  float s = addf(addf(addf(1.0f, 2.0f), addf(3.0f, 4.0f)), addf(5.0f, 6.0f));
  printf("%d\n", (int)(s == 21.0f));
  return 0;
}

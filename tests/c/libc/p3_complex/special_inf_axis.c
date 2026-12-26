// FEATURES: lang.decl.complex-declarator lang.type.float-arith
// ORACLE: any
// Annex G special values, normalized via signbit/isinf/isnan (zero signs and
// inf/nan classification exact; finite parts in fixed 4-decimal format).
// infinite axis inputs

#include <stdio.h>
#include <math.h>
#include <complex.h>

static void pr(long double re, long double im) {
  /* NaN sign is unspecified (C23 7.12/Annex G); mask it with a fixed 0. */
  int nr = isnan(re) != 0, ni = isnan(im) != 0;
  printf("sgn=%d%d inf=%d%d nan=%d%d",
         nr ? 0 : signbit(re) != 0, ni ? 0 : signbit(im) != 0,
         isinf(re) != 0, isinf(im) != 0, nr, ni);
  if (isinf(re) || isnan(re)) printf(" .");
  else if (re == 0) printf(" 0");
  else printf(" %.4f", (double)re);
  if (isinf(im) || isnan(im)) printf(" .\n");
  else if (im == 0) printf(" 0\n");
  else printf(" %.4f\n", (double)im);
}

static long double V(int i) {
  switch (i) {
  case 0: return 0.0L;
  case 1: return -0.0L;
  case 2: return 0.5L;
  case 3: return -0.5L;
  case 4: return 1.0L;
  case 5: return -1.0L;
  case 6: return 2.0L;
  case 7: return -2.0L;
  case 8: return INFINITY;
  case 9: return -INFINITY;
  default: return NAN;
  }
}
static const int P[] = {8,0, 8,1, 9,0, 9,1, 0,8, 1,8, 0,9, 1,9};
#define NP (int)(sizeof P / sizeof P[0] / 2)

static void t_csin(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("csin d %d %d ", i, j);
    pr(creal(csin(CMPLX((double)V(i), (double)V(j)))), cimag(csin(CMPLX((double)V(i), (double)V(j)))));
    printf("csin f %d %d ", i, j);
    pr(crealf(csinf(CMPLXF((float)V(i), (float)V(j)))), cimagf(csinf(CMPLXF((float)V(i), (float)V(j)))));
    printf("csin l %d %d ", i, j);
    pr(creal(csinl(CMPLXL(V(i), V(j)))), cimag(csinl(CMPLXL(V(i), V(j)))));
  }
}

static void t_ccos(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("ccos d %d %d ", i, j);
    pr(creal(ccos(CMPLX((double)V(i), (double)V(j)))), cimag(ccos(CMPLX((double)V(i), (double)V(j)))));
    printf("ccos f %d %d ", i, j);
    pr(crealf(ccosf(CMPLXF((float)V(i), (float)V(j)))), cimagf(ccosf(CMPLXF((float)V(i), (float)V(j)))));
    printf("ccos l %d %d ", i, j);
    pr(creal(ccosl(CMPLXL(V(i), V(j)))), cimag(ccosl(CMPLXL(V(i), V(j)))));
  }
}

static void t_ctan(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("ctan d %d %d ", i, j);
    pr(creal(ctan(CMPLX((double)V(i), (double)V(j)))), cimag(ctan(CMPLX((double)V(i), (double)V(j)))));
    printf("ctan f %d %d ", i, j);
    pr(crealf(ctanf(CMPLXF((float)V(i), (float)V(j)))), cimagf(ctanf(CMPLXF((float)V(i), (float)V(j)))));
    printf("ctan l %d %d ", i, j);
    pr(creal(ctanl(CMPLXL(V(i), V(j)))), cimag(ctanl(CMPLXL(V(i), V(j)))));
  }
}

static void t_csinh(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("csinh d %d %d ", i, j);
    pr(creal(csinh(CMPLX((double)V(i), (double)V(j)))), cimag(csinh(CMPLX((double)V(i), (double)V(j)))));
    printf("csinh f %d %d ", i, j);
    pr(crealf(csinhf(CMPLXF((float)V(i), (float)V(j)))), cimagf(csinhf(CMPLXF((float)V(i), (float)V(j)))));
    printf("csinh l %d %d ", i, j);
    pr(creal(csinhl(CMPLXL(V(i), V(j)))), cimag(csinhl(CMPLXL(V(i), V(j)))));
  }
}

static void t_ccosh(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("ccosh d %d %d ", i, j);
    pr(creal(ccosh(CMPLX((double)V(i), (double)V(j)))), cimag(ccosh(CMPLX((double)V(i), (double)V(j)))));
    printf("ccosh f %d %d ", i, j);
    pr(crealf(ccoshf(CMPLXF((float)V(i), (float)V(j)))), cimagf(ccoshf(CMPLXF((float)V(i), (float)V(j)))));
    printf("ccosh l %d %d ", i, j);
    pr(creal(ccoshl(CMPLXL(V(i), V(j)))), cimag(ccoshl(CMPLXL(V(i), V(j)))));
  }
}

static void t_ctanh(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("ctanh d %d %d ", i, j);
    pr(creal(ctanh(CMPLX((double)V(i), (double)V(j)))), cimag(ctanh(CMPLX((double)V(i), (double)V(j)))));
    printf("ctanh f %d %d ", i, j);
    pr(crealf(ctanhf(CMPLXF((float)V(i), (float)V(j)))), cimagf(ctanhf(CMPLXF((float)V(i), (float)V(j)))));
    printf("ctanh l %d %d ", i, j);
    pr(creal(ctanhl(CMPLXL(V(i), V(j)))), cimag(ctanhl(CMPLXL(V(i), V(j)))));
  }
}

static void t_casin(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("casin d %d %d ", i, j);
    pr(creal(casin(CMPLX((double)V(i), (double)V(j)))), cimag(casin(CMPLX((double)V(i), (double)V(j)))));
    printf("casin f %d %d ", i, j);
    pr(crealf(casinf(CMPLXF((float)V(i), (float)V(j)))), cimagf(casinf(CMPLXF((float)V(i), (float)V(j)))));
    printf("casin l %d %d ", i, j);
    pr(creal(casinl(CMPLXL(V(i), V(j)))), cimag(casinl(CMPLXL(V(i), V(j)))));
  }
}

static void t_cacos(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("cacos d %d %d ", i, j);
    pr(creal(cacos(CMPLX((double)V(i), (double)V(j)))), cimag(cacos(CMPLX((double)V(i), (double)V(j)))));
    printf("cacos f %d %d ", i, j);
    pr(crealf(cacosf(CMPLXF((float)V(i), (float)V(j)))), cimagf(cacosf(CMPLXF((float)V(i), (float)V(j)))));
    printf("cacos l %d %d ", i, j);
    pr(creal(cacosl(CMPLXL(V(i), V(j)))), cimag(cacosl(CMPLXL(V(i), V(j)))));
  }
}

static void t_catan(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("catan d %d %d ", i, j);
    pr(creal(catan(CMPLX((double)V(i), (double)V(j)))), cimag(catan(CMPLX((double)V(i), (double)V(j)))));
    printf("catan f %d %d ", i, j);
    pr(crealf(catanf(CMPLXF((float)V(i), (float)V(j)))), cimagf(catanf(CMPLXF((float)V(i), (float)V(j)))));
    printf("catan l %d %d ", i, j);
    pr(creal(catanl(CMPLXL(V(i), V(j)))), cimag(catanl(CMPLXL(V(i), V(j)))));
  }
}

static void t_casinh(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("casinh d %d %d ", i, j);
    pr(creal(casinh(CMPLX((double)V(i), (double)V(j)))), cimag(casinh(CMPLX((double)V(i), (double)V(j)))));
    printf("casinh f %d %d ", i, j);
    pr(crealf(casinhf(CMPLXF((float)V(i), (float)V(j)))), cimagf(casinhf(CMPLXF((float)V(i), (float)V(j)))));
    printf("casinh l %d %d ", i, j);
    pr(creal(casinhl(CMPLXL(V(i), V(j)))), cimag(casinhl(CMPLXL(V(i), V(j)))));
  }
}

static void t_cacosh(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("cacosh d %d %d ", i, j);
    pr(creal(cacosh(CMPLX((double)V(i), (double)V(j)))), cimag(cacosh(CMPLX((double)V(i), (double)V(j)))));
    printf("cacosh f %d %d ", i, j);
    pr(crealf(cacoshf(CMPLXF((float)V(i), (float)V(j)))), cimagf(cacoshf(CMPLXF((float)V(i), (float)V(j)))));
    printf("cacosh l %d %d ", i, j);
    pr(creal(cacoshl(CMPLXL(V(i), V(j)))), cimag(cacoshl(CMPLXL(V(i), V(j)))));
  }
}

static void t_catanh(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("catanh d %d %d ", i, j);
    pr(creal(catanh(CMPLX((double)V(i), (double)V(j)))), cimag(catanh(CMPLX((double)V(i), (double)V(j)))));
    printf("catanh f %d %d ", i, j);
    pr(crealf(catanhf(CMPLXF((float)V(i), (float)V(j)))), cimagf(catanhf(CMPLXF((float)V(i), (float)V(j)))));
    printf("catanh l %d %d ", i, j);
    pr(creal(catanhl(CMPLXL(V(i), V(j)))), cimag(catanhl(CMPLXL(V(i), V(j)))));
  }
}

static void t_csqrt(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("csqrt d %d %d ", i, j);
    pr(creal(csqrt(CMPLX((double)V(i), (double)V(j)))), cimag(csqrt(CMPLX((double)V(i), (double)V(j)))));
    printf("csqrt f %d %d ", i, j);
    pr(crealf(csqrtf(CMPLXF((float)V(i), (float)V(j)))), cimagf(csqrtf(CMPLXF((float)V(i), (float)V(j)))));
    printf("csqrt l %d %d ", i, j);
    pr(creal(csqrtl(CMPLXL(V(i), V(j)))), cimag(csqrtl(CMPLXL(V(i), V(j)))));
  }
}

static void t_cproj(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("cproj d %d %d ", i, j);
    pr(creal(cproj(CMPLX((double)V(i), (double)V(j)))), cimag(cproj(CMPLX((double)V(i), (double)V(j)))));
    printf("cproj f %d %d ", i, j);
    pr(crealf(cprojf(CMPLXF((float)V(i), (float)V(j)))), cimagf(cprojf(CMPLXF((float)V(i), (float)V(j)))));
    printf("cproj l %d %d ", i, j);
    pr(creal(cprojl(CMPLXL(V(i), V(j)))), cimag(cprojl(CMPLXL(V(i), V(j)))));
  }
}

static void t_conj(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("conj d %d %d ", i, j);
    pr(creal(conj(CMPLX((double)V(i), (double)V(j)))), cimag(conj(CMPLX((double)V(i), (double)V(j)))));
    printf("conj f %d %d ", i, j);
    pr(crealf(conjf(CMPLXF((float)V(i), (float)V(j)))), cimagf(conjf(CMPLXF((float)V(i), (float)V(j)))));
    printf("conj l %d %d ", i, j);
    pr(creal(conjl(CMPLXL(V(i), V(j)))), cimag(conjl(CMPLXL(V(i), V(j)))));
  }
}

static void t_carg(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("carg d %d %d ", i, j);
    pr(carg(CMPLX((double)V(i), (double)V(j))), 0.0L);
    printf("carg f %d %d ", i, j);
    pr(cargf(CMPLXF((float)V(i), (float)V(j))), 0.0L);
    printf("carg l %d %d ", i, j);
    pr(cargl(CMPLXL(V(i), V(j))), 0.0L);
  }
}

static void t_cabs(void) {
  for (int k = 0; k < NP; k++) {
    int i = P[2*k], j = P[2*k+1];
    printf("cabs d %d %d ", i, j);
    pr(cabs(CMPLX((double)V(i), (double)V(j))), 0.0L);
    printf("cabs f %d %d ", i, j);
    pr(cabsf(CMPLXF((float)V(i), (float)V(j))), 0.0L);
    printf("cabs l %d %d ", i, j);
    pr(cabsl(CMPLXL(V(i), V(j))), 0.0L);
  }
}

int main(void) {
  t_csin();
  t_ccos();
  t_ctan();
  t_csinh();
  t_ccosh();
  t_ctanh();
  t_casin();
  t_cacos();
  t_catan();
  t_casinh();
  t_cacosh();
  t_catanh();
  t_csqrt();
  t_cproj();
  t_conj();
  t_carg();
  t_cabs();
  return 0;
}

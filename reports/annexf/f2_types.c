/* Annex F probe: F.2 Types (IEC 60559 binary formats, FLT_EVAL_METHOD, float_t) */
#include <stdio.h>
#include <float.h>
#include <math.h>
#include <fenv.h>

static int fails = 0;
#define CHECK(cond, name) do { \
    if (cond) printf("PASS %s\n", (name)); \
    else { printf("FAIL %s\n", (name)); fails++; } } while (0)

int main(void) {
    printf("sizeof: float=%zu double=%zu long_double=%zu float_t=%zu double_t=%zu\n",
           sizeof(float), sizeof(double), sizeof(long double),
           sizeof(float_t), sizeof(double_t));
    printf("FLT_RADIX=%d FLT_EVAL_METHOD=%d FLT_ROUNDS=%d DECIMAL_DIG=%d\n",
           FLT_RADIX, FLT_EVAL_METHOD, FLT_ROUNDS, DECIMAL_DIG);
    printf("mant_dig: FLT=%d DBL=%d LDBL=%d\n", FLT_MANT_DIG, DBL_MANT_DIG, LDBL_MANT_DIG);
    printf("dig: FLT=%d DBL=%d LDBL=%d\n", FLT_DIG, DBL_DIG, LDBL_DIG);
    printf("max_exp: FLT=%d DBL=%d LDBL=%d\n", FLT_MAX_EXP, DBL_MAX_EXP, LDBL_MAX_EXP);
    printf("min_exp: FLT=%d DBL=%d LDBL=%d\n", FLT_MIN_EXP, DBL_MIN_EXP, LDBL_MIN_EXP);
    printf("epsilon: FLT=%a DBL=%a LDBL=%La\n", FLT_EPSILON, DBL_EPSILON, LDBL_EPSILON);
    printf("min: FLT=%a DBL=%a LDBL=%La\n", FLT_MIN, DBL_MIN, LDBL_MIN);
    printf("max: FLT=%a DBL=%a LDBL=%La\n", FLT_MAX, DBL_MAX, LDBL_MAX);
    printf("true_min: FLT=%a DBL=%a LDBL=%La\n", FLT_TRUE_MIN, DBL_TRUE_MIN, LDBL_TRUE_MIN);
    printf("IS_IEC_60559: FLT=%d DBL=%d LDBL=%d\n",
           FLT_IS_IEC_60559, DBL_IS_IEC_60559, LDBL_IS_IEC_60559);

    CHECK(FLT_RADIX == 2, "FLT_RADIX==2");
    CHECK(FLT_EVAL_METHOD == 0, "FLT_EVAL_METHOD==0 (no excess precision)");
    CHECK(sizeof(float_t) == sizeof(float), "float_t==float");
    CHECK(sizeof(double_t) == sizeof(double), "double_t==double");
    CHECK(FLT_IS_IEC_60559 == 1, "FLT_IS_IEC_60559==1");
    CHECK(DBL_IS_IEC_60559 == 1, "DBL_IS_IEC_60559==1");
    /* plan A: x87 extended is a non-IEC 60559 extended format (F.2p1). */
    CHECK(LDBL_IS_IEC_60559 == 0, "LDBL_IS_IEC_60559==0 (non-IEC extension)");
    CHECK(FLT_MANT_DIG == 24 && DBL_MANT_DIG == 53 && LDBL_MANT_DIG == 64,
          "mantissa digits 24/53/64");
    CHECK(FLT_MAX_EXP == 128 && DBL_MAX_EXP == 1024 && LDBL_MAX_EXP == 16384,
          "max exponents 128/1024/16384");
    CHECK(FLT_MIN_EXP == -125 && DBL_MIN_EXP == -1021 && LDBL_MIN_EXP == -16381,
          "min exponents -125/-1021/-16381");

    /* runtime precision checks (volatile defeats any folding) */
    volatile float f1 = 1.0f;
    CHECK(f1 + 0x1p-23f > 1.0f, "binary32: 1+2^-23 > 1");
    CHECK(f1 + 0x1p-24f == 1.0f, "binary32: 1+2^-24 == 1");
    volatile double d1 = 1.0;
    CHECK(d1 + 0x1p-52 > 1.0, "binary64: 1+2^-52 > 1");
    CHECK(d1 + 0x1p-53 == 1.0, "binary64: 1+2^-53 == 1");
    volatile long double l1 = 1.0L;
    CHECK(l1 + 0x1p-63L > 1.0L, "binary80: 1+2^-63 > 1");
    CHECK(l1 + 0x1p-64L == 1.0L, "binary80: 1+2^-64 == 1");

    /* subnormals */
    CHECK(issubnormal(FLT_TRUE_MIN), "FLT_TRUE_MIN is subnormal");
    CHECK(issubnormal(DBL_TRUE_MIN), "DBL_TRUE_MIN is subnormal");
    CHECK(issubnormal(LDBL_TRUE_MIN), "LDBL_TRUE_MIN is subnormal");
    volatile float fmin = FLT_TRUE_MIN;
    float fh = fmin / 2.0f;
    CHECK(fh == 0.0f, "subnormal/2 underflows to 0");
    volatile double dmin = DBL_TRUE_MIN;
    double dh = dmin * 2.0;
    CHECK(dh == DBL_TRUE_MIN + DBL_TRUE_MIN, "subnormal*2 exact");
    volatile long double lmin = LDBL_TRUE_MIN;
    long double lh = lmin * 2.0L;
    CHECK(lh == LDBL_TRUE_MIN + LDBL_TRUE_MIN, "LDBL subnormal*2 exact");

    /* signed zero */
    CHECK(signbit(-0.0) && !signbit(0.0), "-0.0 literal has sign bit");
    volatile double z = 0.0;
    CHECK(signbit(-z), "-(0.0) is -0.0");
    CHECK(0.0 == -0.0, "-0.0 == 0.0");
    volatile double pz = 1.0, mz = -1.0;
    CHECK(!signbit(pz * z), "+1 * +0 = +0");
    CHECK(signbit(mz * z), "-1 * +0 = -0");
    CHECK(!signbit(z + z), "+0 + +0 = +0");
    CHECK(signbit(-(z + z)), "-0 + -0 = -0");
    CHECK(!signbit(z - z), "+0 - +0 = +0");
    CHECK(signbit(z / -1.0), "+0 / -1 = -0");

    /* infinities and NaNs */
    union { float f; unsigned u; } uf = { INFINITY };
    union { double d; unsigned long long u; } ud = { INFINITY };
    union { double d; unsigned long long u; } un = { NAN };
    printf("INFINITY: float=%08x double=%016llx\n", uf.u, ud.u);
    printf("NAN: double=%016llx\n", un.u);
    CHECK(uf.u == 0x7f800000u, "float INFINITY = 0x7f800000");
    CHECK(ud.u == 0x7ff0000000000000ull, "double INFINITY = 0x7ff0000000000000");
    CHECK(un.u == 0x7ff8000000000000ull, "double NAN = 0x7ff8000000000000 (quiet)");
    CHECK(isinf(INFINITY) && !signbit(INFINITY), "INFINITY positive inf");
    CHECK(isnan(NAN) && !issignaling(NAN), "NAN is quiet NaN");
    CHECK(isnan(DBL_SNAN) && issignaling(DBL_SNAN), "DBL_SNAN is signaling NaN");
    union { double d; unsigned long long u; } us = { DBL_SNAN };
    printf("DBL_SNAN: double=%016llx sNaN=%016llx\n", un.u, us.u);
    CHECK((us.u & 0x7ff0000000000000ull) == 0x7ff0000000000000ull
          && (us.u & 0x0008000000000000ull) == 0
          && (us.u & 0x0007ffffffffffffull) != 0, "DBL_SNAN has sNaN bit pattern");

    /* long double format: x87 80-bit extended */
    volatile long double la = 1.0L, lb = 3.0L;
    printf("1.0L/3.0L = %La\n", la / lb);
    printf("LDBL_MAX/2 = %La\n", LDBL_MAX / 2.0L);
    printf("LDBL_TRUE_MIN*2 = %La\n", LDBL_TRUE_MIN * 2.0L);
    CHECK(la / lb == 0x1.5555555555555556p-2L, "1/3 in binary80 (64-bit mantissa)");

    printf("F.2 probe done: %d failures\n", fails);
    return fails != 0;
}

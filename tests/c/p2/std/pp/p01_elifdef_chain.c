// FEATURES: pp.elifdef
// MODE: pp
// ORACLE: any
#define HAVE_B
#define UNDEF_ME
int a[] = {
#ifdef HAVE_A
  1,
#elifdef HAVE_B
  2,
#elifndef NOPE
  3,
#else
  4,
#endif
  0
};
#ifndef UNDEF_ME
#error UNDEF_ME should not be defined
#endif
int b = 5;

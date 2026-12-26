// FEATURES: libc.stdlib.strfromd
// EXIT: 0
// ORACLE: none
/* C23 7.24.1.2 strfromd: %e/%E/%g/%G conversions. glibc implements
 * strfromd only from 2.40, so the gcc-13/glibc-2.39 oracle cannot
 * compile this test. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(void) {
  char b[64];
  int r;
  r = strfromd(b, sizeof b, "%e", 12345.678);
  if (r != 12 || strcmp(b, "1.234568e+04") != 0) return 1;
  r = strfromd(b, sizeof b, "%E", 12345.678);
  if (r != 12 || strcmp(b, "1.234568E+04") != 0) return 2;
  r = strfromd(b, sizeof b, "%g", 123456789.0);
  if (r != 11 || strcmp(b, "1.23457e+08") != 0) return 3;
  r = strfromd(b, sizeof b, "%g", 0.000123456);
  if (r != 11 || strcmp(b, "0.000123456") != 0) return 4;
  r = strfromd(b, sizeof b, "%g", 0.0000123456);
  if (r != 11 || strcmp(b, "1.23456e-05") != 0) return 5;
  r = strfromd(b, sizeof b, "%G", 123456789.0);
  if (r != 11 || strcmp(b, "1.23457E+08") != 0) return 6;
  r = strfromd(b, sizeof b, "%.3e", 0.0);
  if (r != 9 || strcmp(b, "0.000e+00") != 0) return 7;
  r = strfromd(b, sizeof b, "%e", -2.5e-8);
  if (r != 13 || strcmp(b, "-2.500000e-08") != 0) return 8;
  return 0;
}

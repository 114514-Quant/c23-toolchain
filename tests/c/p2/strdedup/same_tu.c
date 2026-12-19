// p2/strdedup/same_tu: identical literals within one TU are one object
// (the compiler merges them even at -O0); distinct literals stay distinct.
// FEATURES: lang.expr.string-literal-obj lang.lex.string-lit
#include <stdio.h>
int main(void) {
  const char *a = "identical text";
  const char *b = "identical text";
  const char *c = "different text";
  if (a != b) return 1;                 // same bytes + same encoding -> merged
  if (a == c) return 2;                 // different bytes -> separate object
  if (a[0] != 'i' || b[8] != 'l' || c[0] != 'd') return 3;
  if (a[14] != '\0') return 4;
  // two empty literals are one object as well
  const char *e1 = "";
  const char *e2 = "";
  if (e1 != e2) return 5;
  if (e1[0] != '\0') return 6;
  return 0;
}

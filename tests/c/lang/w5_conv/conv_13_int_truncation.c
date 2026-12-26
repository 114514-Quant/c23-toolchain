// FEATURES: lang.type.int-conv
// MODE: run
// ORACLE: any
// 6.3.1.3: conversion to a smaller type keeps the value modulo 2^N
#include <stdio.h>
int main(void) {
  printf("%d\n", (char)300);
  printf("%d\n", (signed char)-129);
  printf("%d\n", (short)70000);
  printf("%d\n", (unsigned char)-1);
  printf("%d\n", (unsigned char)256);
  printf("%d\n", (unsigned short)-1);
  return 0;
}

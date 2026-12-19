// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
// DIAG: conversion lacks type at end of format \[-Wformat=?\]
#include <stdio.h>

int main(void) { printf("abc%"); return 0; }

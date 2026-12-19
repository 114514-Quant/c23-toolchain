#ifndef _ORT_STDIO_H
#define _ORT_STDIO_H
#include <stddef.h>
#include <stdarg.h>
#define EOF (-1)
int printf(const char *restrict fmt, ...);
int sprintf(char *restrict s, const char *restrict fmt, ...);
int snprintf(char *restrict s, size_t n, const char *restrict fmt, ...);
int vsnprintf(char *restrict s, size_t n, const char *restrict fmt, va_list ap);
int puts(const char *s);
int putchar(int c);
#endif

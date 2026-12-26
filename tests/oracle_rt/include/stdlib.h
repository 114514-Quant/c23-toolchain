#ifndef _ORT_STDLIB_H
#define _ORT_STDLIB_H
#include <stddef.h>
#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
void *malloc(size_t n);
void *calloc(size_t n, size_t m);
void *realloc(void *p, size_t n);
void free(void *p);
[[noreturn]] void exit(int status);
[[noreturn]] void abort(void);
int abs(int x);
long labs(long x);
long long llabs(long long x);
int atoi(const char *s);
#endif

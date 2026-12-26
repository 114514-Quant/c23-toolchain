#ifndef _ORT_STDDEF_H
#define _ORT_STDDEF_H
typedef unsigned long size_t;
typedef long ptrdiff_t;
typedef int wchar_t;
typedef struct { long long __ll; long double __ld; } max_align_t;
#if !defined(__clang__) || __clang_major__ >= 16
typedef typeof(nullptr) nullptr_t;
#endif
#define NULL ((void*)0)
#define offsetof(t, m) __builtin_offsetof(t, m)
#define unreachable() __builtin_unreachable()
#endif

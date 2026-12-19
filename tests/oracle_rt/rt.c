/* oracle_rt: minimal freestanding runtime (x86_64 Linux) for test validation with clang. LOCKED. */
#include <stddef.h>
#include <stdarg.h>
#include <stdint.h>

static long sys3(long n, long a, long b, long c) {
  long r;
  __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c) : "rcx", "r11", "memory");
  return r;
}
static long sys6(long n, long a, long b, long c, long d, long e, long f) {
  long r;
  register long r10 __asm__("r10") = d;
  register long r8 __asm__("r8") = e;
  register long r9 __asm__("r9") = f;
  __asm__ volatile("syscall" : "=a"(r) : "a"(n), "D"(a), "S"(b), "d"(c), "r"(r10), "r"(r8), "r"(r9) : "rcx", "r11", "memory");
  return r;
}

static char obuf[4096];
static size_t olen;
static void flush(void) { size_t off = 0; while (off < olen) { long w = sys3(1, 1, (long)(obuf + off), (long)(olen - off)); if (w <= 0) break; off += (size_t)w; } olen = 0; }
static void outc(char c) { if (olen == sizeof obuf) flush(); obuf[olen++] = c; }

void exit(int status) { flush(); sys3(231, status, 0, 0); for (;;) {} }
void abort(void) { flush(); sys3(231, 134, 0, 0); for (;;) {} }

void *memcpy(void *restrict d, const void *restrict s, size_t n) { unsigned char *a = d; const unsigned char *b = s; while (n--) *a++ = *b++; return d; }
void *memmove(void *d, const void *s, size_t n) { unsigned char *a = d; const unsigned char *b = s; if (a < b) { while (n--) *a++ = *b++; } else { while (n) { n--; a[n] = b[n]; } } return d; }
void *memset(void *d, int c, size_t n) { unsigned char *a = d; while (n--) *a++ = (unsigned char)c; return d; }
int memcmp(const void *x, const void *y, size_t n) { const unsigned char *a = x, *b = y; for (; n; n--, a++, b++) if (*a != *b) return *a < *b ? -1 : 1; return 0; }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (unsigned char)*a - (unsigned char)*b; }
int strncmp(const char *a, const char *b, size_t n) { for (; n; n--, a++, b++) { if (*a != *b) return (unsigned char)*a - (unsigned char)*b; if (!*a) return 0; } return 0; }
char *strcpy(char *restrict d, const char *restrict s) { char *r = d; while ((*d++ = *s++)) {} return r; }
char *strncpy(char *restrict d, const char *restrict s, size_t n) { size_t i = 0; for (; i < n && s[i]; i++) d[i] = s[i]; for (; i < n; i++) d[i] = 0; return d; }
char *strcat(char *restrict d, const char *restrict s) { strcpy(d + strlen(d), s); return d; }
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return 0; } }
char *strrchr(const char *s, int c) { const char *r = 0; for (;; s++) { if (*s == (char)c) r = s; if (!*s) return (char *)r; } }
char *strstr(const char *h, const char *n) { size_t k = strlen(n); if (!k) return (char *)h; for (; *h; h++) if (!strncmp(h, n, k)) return (char *)h; return 0; }
int abs(int x) { return x < 0 ? -x : x; }
long labs(long x) { return x < 0 ? -x : x; }
long long llabs(long long x) { return x < 0 ? -x : x; }
int atoi(const char *s) { int neg = 0, v = 0; while (*s == ' ' || (*s >= 9 && *s <= 13)) s++; if (*s == '-' || *s == '+') neg = *s++ == '-'; while (*s >= '0' && *s <= '9') v = v * 10 + (*s++ - '0'); return neg ? -v : v; }

/* bump allocator with size header */
static char *heap_cur, *heap_end;
void *malloc(size_t n) {
  n = (n + 15) & ~(size_t)15;
  if (!heap_cur || (size_t)(heap_end - heap_cur) < n + 16) {
    size_t sz = n + 16 > (1u << 24) ? n + 16 : (1u << 24);
    long p = sys6(9, 0, (long)sz, 3, 0x22, -1, 0);
    if (p < 0 && p > -4096) return 0;
    heap_cur = (char *)p; heap_end = heap_cur + sz;
  }
  *(size_t *)heap_cur = n;
  void *r = heap_cur + 16; heap_cur += n + 16; return r;
}
void free(void *p) { (void)p; }
void *calloc(size_t n, size_t m) { void *p = malloc(n * m); if (p) memset(p, 0, n * m); return p; }
void *realloc(void *p, size_t n) { void *q = malloc(n); if (p && q) { size_t old = *(size_t *)((char *)p - 16); memcpy(q, p, old < n ? old : n); } return q; }

/* printf core */
typedef struct { char *buf; size_t cap, len; int tostdout; } Sink;
static void sput(Sink *s, char c) { if (s->tostdout) outc(c); else if (s->len + 1 < s->cap) s->buf[s->len] = c; s->len++; }
static void spad(Sink *s, char c, int n) { while (n-- > 0) sput(s, c); }

static int vfmt(Sink *s, const char *f, va_list ap) {
  for (; *f; f++) {
    if (*f != '%') { sput(s, *f); continue; }
    f++;
    int left = 0, plus = 0, space = 0, zero = 0, alt = 0;
    for (;; f++) { if (*f == '-') left = 1; else if (*f == '+') plus = 1; else if (*f == ' ') space = 1; else if (*f == '0') zero = 1; else if (*f == '#') alt = 1; else break; }
    int width = 0, prec = -1;
    if (*f == '*') { width = va_arg(ap, int); if (width < 0) { left = 1; width = -width; } f++; } else while (*f >= '0' && *f <= '9') width = width * 10 + (*f++ - '0');
    if (*f == '.') { f++; prec = 0; if (*f == '*') { prec = va_arg(ap, int); f++; } else while (*f >= '0' && *f <= '9') prec = prec * 10 + (*f++ - '0'); }
    int lm = 0; /* 1=hh 2=h 3=l 4=ll 5=z/t/j */
    if (*f == 'h') { f++; lm = 2; if (*f == 'h') { f++; lm = 1; } }
    else if (*f == 'l') { f++; lm = 3; if (*f == 'l') { f++; lm = 4; } }
    else if (*f == 'z' || *f == 't' || *f == 'j') { f++; lm = 5; }
    char c = *f;
    if (c == '%') { sput(s, '%'); continue; }
    if (c == 'c') { char ch = (char)va_arg(ap, int); if (!left) spad(s, ' ', width - 1); sput(s, ch); if (left) spad(s, ' ', width - 1); continue; }
    if (c == 's') {
      const char *str = va_arg(ap, const char *); if (!str) str = "(null)";
      int n = (int)strlen(str); if (prec >= 0 && prec < n) n = prec;
      if (!left) spad(s, ' ', width - n); for (int i = 0; i < n; i++) sput(s, str[i]); if (left) spad(s, ' ', width - n);
      continue;
    }
    unsigned long long u; int neg = 0, base = 10, upper = 0;
    if (c == 'd' || c == 'i') {
      long long v = lm == 3 || lm == 4 || lm == 5 ? va_arg(ap, long long) : va_arg(ap, int);
      if (lm == 1) v = (signed char)v; else if (lm == 2) v = (short)v;
      neg = v < 0; u = neg ? 0ULL - (unsigned long long)v : (unsigned long long)v;
    } else if (c == 'u' || c == 'x' || c == 'X' || c == 'o' || c == 'p') {
      if (c == 'p') { u = (unsigned long long)(uintptr_t)va_arg(ap, void *); alt = 1; base = 16; }
      else {
        u = lm == 3 || lm == 4 || lm == 5 ? va_arg(ap, unsigned long long) : va_arg(ap, unsigned int);
        if (lm == 1) u = (unsigned char)u; else if (lm == 2) u = (unsigned short)u;
        base = c == 'o' ? 8 : c == 'u' ? 10 : 16; upper = c == 'X';
      }
    } else { sput(s, '%'); sput(s, c); continue; }
    char dig[64]; int nd = 0;
    while (u) { int d = (int)(u % (unsigned)base); dig[nd++] = (char)(d < 10 ? '0' + d : (upper ? 'A' : 'a') + d - 10); u /= (unsigned)base; }
    if (prec < 0 && nd == 0) dig[nd++] = '0';
    int zeros = prec > nd ? prec - nd : 0;
    if (base == 8 && alt && zeros == 0 && (nd == 0 || dig[nd - 1] != '0')) zeros = 1;
    const char *pfx = neg ? "-" : plus && (c == 'd' || c == 'i') ? "+" : space && (c == 'd' || c == 'i') ? " " : "";
    const char *hx = base == 16 && alt && (nd > 0 || c == 'p') ? (upper ? "0X" : "0x") : "";
    int len = (int)strlen(pfx) + (int)strlen(hx) + zeros + nd;
    if (zero && !left && prec < 0) { zeros += width - len; if (zeros < 0) zeros = 0; len = (int)strlen(pfx) + (int)strlen(hx) + zeros + nd; }
    if (!left) spad(s, ' ', width - len);
    for (const char *p = pfx; *p; p++) sput(s, *p);
    for (const char *p = hx; *p; p++) sput(s, *p);
    spad(s, '0', zeros);
    while (nd) sput(s, dig[--nd]);
    if (left) spad(s, ' ', width - len);
  }
  return (int)s->len;
}
int printf(const char *restrict fmt, ...) { Sink s = {0, 0, 0, 1}; va_list ap; va_start(ap, fmt); int r = vfmt(&s, fmt, ap); va_end(ap); return r; }
int vsnprintf(char *restrict b, size_t n, const char *restrict fmt, va_list ap) { Sink s = {b, n, 0, 0}; int r = vfmt(&s, fmt, ap); if (n) b[s.len < n ? s.len : n - 1] = 0; return r; }
int snprintf(char *restrict b, size_t n, const char *restrict fmt, ...) { va_list ap; va_start(ap, fmt); int r = vsnprintf(b, n, fmt, ap); va_end(ap); return r; }
int sprintf(char *restrict b, const char *restrict fmt, ...) { va_list ap; va_start(ap, fmt); int r = vsnprintf(b, (size_t)-1 / 2, fmt, ap); va_end(ap); return r; }
int putchar(int c) { outc((char)c); return (unsigned char)c; }
int puts(const char *str) { while (*str) outc(*str++); outc('\n'); return 0; }

int main(int, char **, char **);
__attribute__((used)) void __ort_start_c(long *sp) {
  int argc = (int)sp[0]; char **argv = (char **)(sp + 1); char **envp = argv + argc + 1;
  exit(main(argc, argv, envp));
}
__asm__(".text\n.globl _start\n_start:\n xor %ebp,%ebp\n mov %rsp,%rdi\n and $-16,%rsp\n call __ort_start_c\n hlt\n");

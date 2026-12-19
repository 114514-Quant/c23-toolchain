/* lean-c23: <stdio.h> — C23 standard input/output (ISO/IEC 9899:2024 §7.31).
 * Wave 1 specification header. Self-contained: defines size_t, va_list and NULL
 * directly (the freestanding include/ directory may not carry the other standard
 * headers yet); the definitions are identical to <stddef.h>/<stdarg.h>, and C23
 * allows identical typedef redefinition, so any include order works.
 * FILE is opaque: typedef struct _c23_FILE FILE (full type in libc internal). */
#ifndef _C23_STDIO_H
#define _C23_STDIO_H

#define __STDC_VERSION_STDIO_H__ 202311L

typedef unsigned long size_t;
typedef __builtin_va_list va_list;

#ifndef NULL
#define NULL ((void *)0)
#endif

/* limits and mode constants */
#define BUFSIZ 8192
#define EOF (-1)
#define FOPEN_MAX 16
#define FILENAME_MAX 4096
#define L_tmpnam 64
#define TMP_MAX 10000
#define _PRINTF_NAN_LEN_MAX 32

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2

typedef long long fpos_t;

typedef struct _c23_FILE FILE;

extern FILE *stdin;
extern FILE *stdout;
extern FILE *stderr;

/* file and stream operations */
int remove(const char *filename);
int rename(const char *old, const char *new);
FILE *tmpfile(void);
char *tmpnam(char *s);
int fclose(FILE *stream);
int fflush(FILE *stream);
FILE *fopen(const char * restrict filename, const char * restrict mode);
FILE *freopen(const char * restrict filename, const char * restrict mode,
              FILE * restrict stream);
void setbuf(FILE * restrict stream, char * restrict buf);
int setvbuf(FILE * restrict stream, char * restrict buf, int mode, size_t size);

/* formatted input/output */
int fprintf(FILE * restrict stream, const char * restrict format, ...);
int fscanf(FILE * restrict stream, const char * restrict format, ...);
int printf(const char * restrict format, ...);
int scanf(const char * restrict format, ...);
int snprintf(char * restrict s, size_t n, const char * restrict format, ...);
int sprintf(char * restrict s, const char * restrict format, ...);
int sscanf(const char * restrict s, const char * restrict format, ...);
int vfprintf(FILE * restrict stream, const char * restrict format, va_list arg);
int vfscanf(FILE * restrict stream, const char * restrict format, va_list arg);
int vprintf(const char * restrict format, va_list arg);
int vscanf(const char * restrict format, va_list arg);
int vsnprintf(char * restrict s, size_t n, const char * restrict format,
              va_list arg);
int vsprintf(char * restrict s, const char * restrict format, va_list arg);
int vsscanf(const char * restrict s, const char * restrict format, va_list arg);

/* character input/output */
int fgetc(FILE *stream);
char *fgets(char * restrict s, int n, FILE * restrict stream);
int fputc(int c, FILE *stream);
int fputs(const char * restrict s, FILE * restrict stream);
int getc(FILE *stream);
int getchar(void);
int putc(int c, FILE *stream);
int putchar(int c);
int puts(const char *s);
int ungetc(int c, FILE *stream);

/* direct input/output */
size_t fread(void * restrict ptr, size_t size, size_t nmemb,
             FILE * restrict stream);
size_t fwrite(const void * restrict ptr, size_t size, size_t nmemb,
              FILE * restrict stream);

/* file positioning */
int fgetpos(FILE * restrict stream, fpos_t * restrict pos);
int fseek(FILE *stream, long offset, int whence);
int fsetpos(FILE *stream, const fpos_t *pos);
long ftell(FILE *stream);
void rewind(FILE *stream);

/* error handling */
void clearerr(FILE *stream);
int feof(FILE *stream);
int ferror(FILE *stream);
void perror(const char *s);

/* Phase 2 (ELEC-500): POSIX/GNU extensions, hidden in strict ISO modes (docs/PHASE2.md). */
#include <bits/features.h>
#if __C23_POSIX_VISIBLE
#include <bits/posix_stdio.h>
#endif

#if defined(__STDC_WANT_LIB_EXT1__) && __STDC_WANT_LIB_EXT1__ == 1   /* C23 Annex K */
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>
#include <bits/annexk_stdio.h>
#endif

#endif /* _C23_STDIO_H */

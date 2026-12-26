// FEATURES: lang.prog.multi-file lang.decl.storage-extern lang.expr.addr-deref
// MODE: run
// CFLAGS: -fPIE -pie
// FILES: aux/pie01_data.c
// Static PIE smoke test: a directly runnable ET_DYN image — printf, a pointer
// to its own global, cross-object data and function pointers, a .rodata string
// pointer, and stdio to a file all work after self-relocation.
#include <stdio.h>

extern int pie01_val;
extern int *pie01_ptr;
int pie01_twice(int x);

int g_val = 42;
int *g_ptr = &g_val;              /* R_X86_64_64 to .data */
const char *g_str = "static-string";
int (*g_fn)(int) = pie01_twice;   /* cross-object function pointer */

int main(void) {
  printf("hello\n");
  printf("ptr=%d %d %d\n", g_ptr == &g_val, *g_ptr, *pie01_ptr);
  printf("str=%s fn=%d\n", g_str, g_fn(20));
  printf("aux=%d\n", pie01_val);

  FILE *f = fopen("pie01.txt", "w");
  if (!f) return 3;
  fputs("file-line\n", f);
  fclose(f);
  f = fopen("pie01.txt", "r");
  if (!f) return 4;
  char line[32] = { 0 };
  if (!fgets(line, sizeof line, f)) { fclose(f); return 5; }
  fclose(f);
  printf("file=%s", line);
  return 0;
}

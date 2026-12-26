// FEATURES: libc.stdio.fopen libc.stdio.fclose libc.stdio_posix.fdopen libc.stdio.fwrite libc.stdio.fread
// MODE: run
// EXIT: 0
// TIMEOUT: 30
// ORACLE: any
// exit() flushes every open output stream, including streams beyond the
// 17th and streams written from an atexit handler to an fdopen'd stream
// (the private pool's atexit flush cannot cover those).  The child process
// writes and exits; the parent verifies every file.
// CFLAGS: -D_DEFAULT_SOURCE
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>

static FILE *late;

static void write_late(void) { fputs("late", late); }

static void child(void) {
  char name[32];
  atexit(write_late); /* registered before the first fdopen */
  for (int i = 0; i < 20; i++) {
    snprintf(name, sizeof name, "t93_%02d.dat", i);
    FILE *f = fopen(name, "w");
    if (f == NULL)
      _exit(2);
    fputs("data", f);
  }
  FILE *plain = fopen("t93_plain.dat", "w");
  fputs("plain", plain);
  fflush(plain); /* deterministic prefix; "late" must append at exit */
  late = fdopen(fileno(plain), "w");
  /* return; main() exits via exit() so atexit handlers and the
   * flush-all path actually run */
}


int main(void) {
  pid_t pid = fork();
  if (pid == 0) {
    child();
    exit(0); /* exit(): atexit handlers, then flush of every open stream */
  }
  int st = 0;
  waitpid(pid, &st, 0);
  if (st != 0) {
    printf("child status %d: FAIL\n", st);
    return 1;
  }
  int bad = 0;
  char name[32];
  for (int i = 0; i < 20; i++) {
    char b[16] = { 0 };
    snprintf(name, sizeof name, "t93_%02d.dat", i);
    FILE *f = fopen(name, "r");
    size_t n = f ? fread(b, 1, sizeof b - 1, f) : 0;
    if (f) fclose(f);
    if (n != 4 || strcmp(b, "data") != 0) {
      printf("%s after exit: FAIL (n=%d)\n", name, (int)n);
      bad = 1;
    }
  }
  FILE *f = fopen("t93_plain.dat", "r");
  char b[16] = { 0 };
  size_t n = f ? fread(b, 1, sizeof b - 1, f) : 0;
  if (f) fclose(f);
  if (n != 9 || strcmp(b, "plainlate") != 0) {
    printf("plain+late after exit: FAIL (n=%d)\n", (int)n);
    bad = 1;
  }
  if (!bad)
    printf("t93_exit ok\n");
  return bad;
}

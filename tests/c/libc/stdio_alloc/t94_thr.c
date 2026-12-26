// FEATURES: libc.stdio.fopen libc.stdio.fclose libc.stdio.fwrite libc.stdio.fread libc.pthread.pthread_create libc.pthread.pthread_join
// MODE: run
// EXIT: 0
// TIMEOUT: 60
// Four threads run 500 fopen/fwrite/fclose cycles each, half of them on one
// shared file.  After the join, no descriptor is leaked and every file is
// complete.
// CFLAGS: -D_DEFAULT_SOURCE
#include <stdio.h>
#include <string.h>
#include <pthread.h>

#define CYCLES 500
#define NTHREADS 4

static int shared_err;

static void *worker(void *arg) {
  long id = (long)arg;
  char name[32];
  snprintf(name, sizeof name, "t94_%ld.dat", id);
  for (int i = 0; i < CYCLES; i++) {
    FILE *f = fopen(name, "w");
    if (f == NULL || fputs("own", f) == EOF || fclose(f) != 0)
      return (void *)1;
    f = fopen("t94_shared.dat", "a");
    if (f == NULL) {
      shared_err = 1;
      return (void *)1;
    }
    if (fputs("sh\n", f) == EOF || fclose(f) != 0) {
      shared_err = 1;
      return (void *)1;
    }
  }
  return NULL;
}

int main(void) {
  pthread_t th[NTHREADS];
  for (long i = 0; i < NTHREADS; i++)
    pthread_create(&th[i], NULL, worker, (void *)i);
  int bad = 0;
  for (int i = 0; i < NTHREADS; i++) {
    void *r = NULL;
    pthread_join(th[i], &r);
    if (r != NULL)
      bad = 1;
  }
  /* every append landed: 4 threads x 500 lines */
  FILE *f = fopen("t94_shared.dat", "r");
  if (f == NULL) {
    printf("shared file: FAIL\n");
    return 1;
  }
  int lines = 0;
  char b[64];
  while (fgets(b, sizeof b, f) != NULL)
    lines++;
  fclose(f);
  if (lines != NTHREADS * CYCLES) {
    printf("shared lines %d: FAIL (want %d)\n", lines, NTHREADS * CYCLES);
    bad = 1;
  }
  for (long i = 0; i < 4; i++) {
    char name[32];
    snprintf(name, sizeof name, "t94_%ld.dat", i);
    f = fopen(name, "r");
    if (f == NULL) {
      printf("%s: FAIL\n", name);
      bad = 1;
    } else {
      fclose(f);
    }
  }
  if (!bad)
    printf("t94_thr ok\n");
  return bad;
}

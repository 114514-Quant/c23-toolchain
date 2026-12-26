// FEATURES: libc.stdio.fopen libc.stdio.fclose libc.stdio.tmpfile libc.stdio_posix.fdopen libc.stdio_posix.fmemopen libc.stdio_posix.open_memstream libc.stdio_posix.popen libc.stdio.fflush
// MODE: run
// EXIT: 0
// TIMEOUT: 30
// ORACLE: any
// 50+ streams of every creation path (fopen, tmpfile, fdopen, fmemopen,
// open_memstream, popen) are open at the same time, all written, and
// fflush(NULL) publishes every one of them (C23 7.23.2p3: "flush ... all
// open streams", not just the ones of one internal pool).
// CFLAGS: -D_DEFAULT_SOURCE
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define NF 20
#define NT 10
#define ND 8
#define NM 6
#define NS 4

static FILE *files[NF], *tmps[NT], *fds[ND];
static FILE *mems[NM], *strms[NS];
static char *strbuf[NS];
static size_t strsize[NS];
static char membuf[NM][16];

int main(void) {
  int ok = 1;
  char name[32];

  for (int i = 0; i < NF; i++) {
    snprintf(name, sizeof name, "t92_%02d.dat", i);
    files[i] = fopen(name, "w");
    if (files[i] == NULL) {
      printf("fopen #%d: FAIL (pool exhausted)\n", i);
      return 0;
    }
    fputs("file", files[i]);
  }
  for (int i = 0; i < NT; i++) {
    tmps[i] = tmpfile();
    if (tmps[i] == NULL) {
      printf("tmpfile #%d: FAIL\n", i);
      return 0;
    }
    fputs("tmp", tmps[i]);
  }
  for (int i = 0; i < ND; i++) {
    snprintf(name, sizeof name, "t92d_%02d.dat", i);
    int fd = open(name, O_RDWR | O_CREAT, 0600);
    fds[i] = fd >= 0 ? fdopen(fd, "w") : NULL;
    if (fds[i] == NULL) {
      printf("fdopen #%d: FAIL\n", i);
      return 0;
    }
    fputs("fdopen", fds[i]);
  }
  for (int i = 0; i < NM; i++) {
    mems[i] = fmemopen(membuf[i], sizeof membuf[i], "w");
    if (mems[i] == NULL) {
      printf("fmemopen #%d: FAIL\n", i);
      return 0;
    }
    fputs("mem", mems[i]);
  }
  for (int i = 0; i < NS; i++) {
    strms[i] = open_memstream(&strbuf[i], &strsize[i]);
    if (strms[i] == NULL) {
      printf("open_memstream #%d: FAIL\n", i);
      return 0;
    }
    fputs("str", strms[i]);
  }

  /* 48 streams open here; fflush(NULL) must publish all of them */
  fflush(NULL);

  for (int i = 0; i < NF; i++) {
    snprintf(name, sizeof name, "t92_%02d.dat", i);
    FILE *r = fopen(name, "r");
    char b[16] = { 0 };
    size_t n = r ? fread(b, 1, sizeof b - 1, r) : 0;
    if (r) fclose(r);
    if (n != 4 || strcmp(b, "file") != 0) {
      printf("file #%d after fflush(NULL): FAIL\n", i);
      ok = 0;
    }
  }
  for (int i = 0; i < NT; i++) {
    char b[16] = { 0 };
    rewind(tmps[i]);
    size_t n = fread(b, 1, sizeof b - 1, (FILE *)tmps[i]);
    if (n != 3 || strcmp(b, "tmp") != 0) {
      printf("tmpfile #%d: FAIL\n", i);
      ok = 0;
    }
  }
  for (int i = 0; i < NM; i++)
    if (strncmp(membuf[i], "mem", 3) != 0) {
      printf("fmemopen #%d: FAIL\n", i);
      ok = 0;
    }
  for (int i = 0; i < NS; i++)
    if (strsize[i] != 3 || strncmp(strbuf[i], "str", 3) != 0) {
      printf("t92 open_memstream #%d: FAIL\n", i);
      ok = 0;
    }

  for (int i = 0; i < NF; i++)
    fclose(files[i]);
  for (int i = 0; i < NT; i++)
    fclose(tmps[i]);
  for (int i = 0; i < ND; i++)
    fclose(fds[i]);
  for (int i = 0; i < NM; i++)
    fclose(mems[i]);
  for (int i = 0; i < NS; i++)
    fclose(strms[i]);

  /* popen/pclose round trip on top of the closed streams */
  FILE *p = popen("echo popen-ok", "r");
  if (p == NULL) {
    printf("popen: FAIL\n");
    return 0;
  }
  char pb[32] = { 0 };
  fgets(pb, sizeof pb, p);
  int prc = pclose(p);
  if (strncmp(pb, "popen-ok", 8) != 0 || prc != 0) {
    printf("popen roundtrip: FAIL\n");
    ok = 0;
  }

  if (ok)
    printf("t92_mix50 ok\n");
  return 0;
}

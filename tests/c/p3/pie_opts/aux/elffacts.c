// Shared helper for the pie_opts suite (linked into every run-mode test via
// FILES): prints the ELF facts of the running image -- e_type (2 = ET_EXEC,
// 3 = ET_DYN), whether a PT_INTERP program header is present, and how many
// DT_NEEDED entries the dynamic section has -- followed by the __PIE__ /
// __PIC__ macro values as seen when this file was compiled.
#include <stdio.h>

static FILE *ef;

static int rd(unsigned long off, void *dst, unsigned long n) {
  return fseek(ef, (long)off, SEEK_SET) == 0 && fread(dst, 1, n, ef) == n;
}

static unsigned rd16(unsigned long off) {
  unsigned char b[2] = {0, 0};
  rd(off, b, 2);
  return (unsigned)b[0] | (unsigned)b[1] << 8;
}

static unsigned rd32(unsigned long off) {
  unsigned char b[4] = {0, 0, 0, 0};
  rd(off, b, 4);
  return (unsigned)b[0] | (unsigned)b[1] << 8 | (unsigned)b[2] << 16 |
         (unsigned)b[3] << 24;
}

static unsigned long rd64(unsigned long off) {
  unsigned char b[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  unsigned long v = 0;
  int i;
  rd(off, b, 8);
  for (i = 7; i >= 0; i--)
    v = v << 8 | b[i];
  return v;
}

static void elffacts(void) {
  unsigned etype, phentsize, phnum, i;
  unsigned long phoff;
  unsigned interp = 0, needed = 0;
  ef = fopen("/proc/self/exe", "rb");
  if (ef == 0) {
    printf("elf=open-failed\n");
    return;
  }
  etype = rd16(0x10);      /* e_type */
  phoff = rd64(0x20);      /* e_phoff */
  phentsize = rd16(0x36);  /* e_phentsize */
  phnum = rd16(0x38);      /* e_phnum */
  for (i = 0; i < phnum; i++) {
    unsigned long base = phoff + (unsigned long)i * phentsize;
    unsigned ptype = rd32(base);
    if (ptype == 3) /* PT_INTERP */
      interp = 1;
    if (ptype == 2) { /* PT_DYNAMIC */
      unsigned long off = rd64(base + 8), sz = rd64(base + 32), j;
      for (j = 0; j + 16 <= sz; j += 16) {
        unsigned long tag = rd64(off + j);
        if (tag == 0) /* DT_NULL */
          break;
        if (tag == 1) /* DT_NEEDED */
          needed++;
      }
    }
  }
  printf("type=%u interp=%u needed=%u\n", etype, interp, needed);
  fclose(ef);
}

void report(void) {
#ifdef __PIE__
  printf("pie=%d\n", (int)__PIE__);
#else
  printf("pie=0\n");
#endif
#ifdef __PIC__
  printf("pic=%d\n", (int)__PIC__);
#else
  printf("pic=0\n");
#endif
  elffacts();
}

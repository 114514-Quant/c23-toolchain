// FEATURES: libc.sys_types.ssize_t libc.sys_types.off_t libc.sys_types.pid_t libc.sys_types.uid_t libc.sys_types.gid_t libc.sys_types.mode_t libc.sys_types.dev_t libc.sys_types.ino_t libc.sys_types.nlink_t libc.sys_types.blksize_t libc.sys_types.blkcnt_t libc.sys_types.id_t libc.sys_types.useconds_t libc.sys_types.suseconds_t libc.sys_types.clockid_t
// EXIT: 0
// ORACLE: any
#define _GNU_SOURCE 1
#include <unistd.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include <string.h>
#include <errno.h>

int main(void) {
  if (sizeof(ssize_t) != sizeof(long)) return 1;
  if (sizeof(off_t) != 8) return 2;
  if (sizeof(pid_t) < sizeof(int)) return 3;
  if (sizeof(uid_t) != sizeof(gid_t)) return 2;
  if (sizeof(mode_t) < 4) return 5;
  if (sizeof(dev_t) != 8 || sizeof(ino_t) != 8) return 6;
  if (sizeof(nlink_t) != 8) return 7;
  if (sizeof(blksize_t) != 8 || sizeof(blkcnt_t) != 8) return 8;
  if (sizeof(id_t) < 4) return 9;
  if (sizeof(uid_t) < 4 || sizeof(gid_t) < 4) return 10;
  if (sizeof(useconds_t) != 4 || sizeof(suseconds_t) != 8) return 11;
  if (sizeof(clockid_t) < 4) return 12;
  ssize_t s = -1; if (s >= 0) return 13;
  pid_t p = 1234; uid_t u = 0; gid_t g = 0; mode_t m = 0644; off_t o = 1;
  dev_t d = 0; ino_t i = 0; nlink_t n = 1; blksize_t bs = 4096; blkcnt_t bc = 8;
  id_t id = 7; useconds_t us = 100; suseconds_t sus = -5; clockid_t ck = 0;
  if (p != 1234 || u != 0 || g != 0 || m != 0644 || o != 1) return 14;
  if (d != 0 || i != 0 || n != 1 || bs != 4096 || bc != 8) return 15;
  if (id != 7 || us != 100 || sus != -5 || ck != 0) return 16;
  return 0;
}

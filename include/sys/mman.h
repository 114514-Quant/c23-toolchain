/* <sys/mman.h> — POSIX memory management (phase 2, ELEC-500).
 * OWNER: task PH2-POSIX-TIME.
 *
 * The flag values follow the Linux x86-64 kernel ABI, so they can be passed
 * to mmap(2)/mprotect(2)/msync(2)/madvise(2)/mremap(2) unchanged. */
#ifndef _SYS_MMAN_H
#define _SYS_MMAN_H

/* size_t and off_t, defined here so the header is self-contained
 * (-nostdinc).  Duplicate identical typedefs across headers are valid C. */
#ifndef _C23_SIZE_T_DEFINED
#define _C23_SIZE_T_DEFINED
typedef unsigned long size_t;
#endif
#ifndef _C23_OFF_T_DEFINED
#define _C23_OFF_T_DEFINED
typedef long off_t;   /* LP64: 64-bit file offset */
#endif

/* Memory protection (Linux prot bits). */
#define PROT_NONE  0x0
#define PROT_READ  0x1
#define PROT_WRITE 0x2
#define PROT_EXEC  0x4

/* Mapping flags (Linux map flags). */
#define MAP_SHARED     0x01
#define MAP_PRIVATE    0x02
#define MAP_FIXED      0x10
#define MAP_ANONYMOUS  0x20
#define MAP_ANON       MAP_ANONYMOUS

/* msync flags (Linux msync flags). */
#define MS_ASYNC      1
#define MS_INVALIDATE 2
#define MS_SYNC       4

/* madvise advice (Linux madvise values). */
#define MADV_NORMAL     0
#define MADV_RANDOM     1
#define MADV_SEQUENTIAL 2
#define MADV_WILLNEED   3
#define MADV_DONTNEED   4

/* mremap flags. */
#define MREMAP_MAYMOVE 1
#define MREMAP_FIXED   2

/* mmap failure marker. */
#define MAP_FAILED ((void *) -1)

#ifdef __cplusplus
extern "C" {
#endif

/* Maps length bytes starting at byte offset (fd, offset); addr is only a
 * hint unless MAP_FIXED.  Returns the mapping address, or MAP_FAILED with
 * errno set. */
void *mmap(void *addr, size_t length, int prot, int flags, int fd,
           off_t offset);

/* Removes the mappings in [addr, addr+length); addr must be page-aligned.
 * Returns 0, or -1 with errno set. */
int munmap(void *addr, size_t length);

/* Changes the protection of [addr, addr+length); addr must be page-aligned.
 * Returns 0, or -1 with errno set (ENOMEM: not fully mapped). */
int mprotect(void *addr, size_t length, int prot);

/* Flushes the mapping's dirty pages; MS_SYNC blocks until the writeback
 * finished, MS_ASYNC only schedules it.  Returns 0, or -1 with errno set
 * (EINVAL: both MS_SYNC and MS_ASYNC, or unaligned addr). */
int msync(void *addr, size_t length, int flags);

/* Gives the kernel advice about [addr, addr+length) (MADV_*).  Returns 0,
 * or -1 with errno set (EINVAL: unknown advice, ENOMEM: not mapped). */
int madvise(void *addr, size_t length, int advice);

/* Expands or shrinks the mapping at old_address (old_size bytes) to
 * new_size bytes.  MREMAP_MAYMOVE allows moving; MREMAP_FIXED requires a
 * fifth argument, the target address.  Returns the (possibly new) address,
 * or MAP_FAILED with errno set. */
void *mremap(void *old_address, size_t old_size, size_t new_size, int flags,
             ...);

#ifdef __cplusplus
}
#endif

#endif /* !_SYS_MMAN_H */

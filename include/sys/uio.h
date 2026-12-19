/* sys/uio.h — POSIX §3.5 scatter/gather I/O (readv/writev).
 * lean-c23 phase 2 (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * struct iovec is the POSIX layout { void *iov_base; size_t iov_len; },
 * which is also the kernel ABI for readv(2) (SYS_readv 19) and
 * writev(2) (SYS_writev 20). The kernel caps iovcnt at IOV_MAX (1024).
 */
#ifndef _C23_SYS_UIO_H
#define _C23_SYS_UIO_H

#ifdef __cplusplus
extern "C" {
#endif

/* size_t and NULL, defined here so the header is self-contained
 * (-nostdinc). Duplicate identical typedefs/macro definitions across
 * headers are valid C. */
#ifndef _C23_SIZE_T_DEFINED
#define _C23_SIZE_T_DEFINED
typedef unsigned long size_t;
#endif
#ifndef _C23_NULL_DEFINED
#define _C23_NULL_DEFINED
#define NULL ((void *)0)
#endif

/* ssize_t: signed size (long on LP64). */
#ifndef _C23_SSIZE_T_DEFINED
#define _C23_SSIZE_T_DEFINED
typedef long ssize_t;
#endif

struct iovec {
	void   *iov_base;   /* base address of the buffer */
	size_t  iov_len;    /* length of the buffer */
};

/* Maximum number of iovec entries per call (Linux IOV_MAX). */
#define IOV_MAX 1024

ssize_t readv(int fd, const struct iovec *iov, int iovcnt);
ssize_t writev(int fd, const struct iovec *iov, int iovcnt);

#ifdef __cplusplus
}
#endif

#endif /* !_C23_SYS_UIO_H */

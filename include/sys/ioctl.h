/* sys/ioctl.h — POSIX §3.4 ioctl() and the terminal/window request codes.
 * lean-c23 phase 2 (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * ioctl() is variadic: the third argument, when present, is passed to the
 * kernel unchanged (a pointer for TIOCGWINSZ/TIOCSWINSZ/FIONREAD, an int
 * address for FIONBIO). Request codes are the Linux x86-64 values.
 */
#ifndef _C23_SYS_IOCTL_H
#define _C23_SYS_IOCTL_H

#ifdef __cplusplus
extern "C" {
#endif

/* Window size of a terminal (TIOCGWINSZ / TIOCSWINSZ argument). */
struct winsize {
	unsigned short ws_row;    /* rows, in characters */
	unsigned short ws_col;    /* columns, in characters */
	unsigned short ws_xpixel; /* width, in pixels (often 0) */
	unsigned short ws_ypixel; /* height, in pixels (often 0) */
};

/* Terminal window size requests (asm-generic/ioctls.h, x86-64). */
#define TIOCGWINSZ 0x5413   /* get struct winsize */
#define TIOCSWINSZ 0x5414   /* set struct winsize */

/* Generic device requests. */
#define FIONREAD 0x541B     /* number of bytes available for reading, int */
#define FIONBIO  0x5421     /* set non-blocking I/O mode, int */

int ioctl(int fd, int request, ...);

#ifdef __cplusplus
}
#endif

#endif /* !_C23_SYS_IOCTL_H */

/* termios.h — POSIX §11 terminal interface (struct termios, tcgetattr/tcsetattr).
 * lean-c23 phase 2 (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * The structure and every constant follow the Linux x86-64 kernel ABI
 * (include/uapi/asm-generic/termbits.h): TCGETS/TCSETS (0x5401/0x5402) copy
 * this 60-byte object to and from the tty driver, so the field order, NCCS
 * and the c_cc indices must not change. tcgetattr/tcsetattr are implemented
 * with those ioctls (libc/src/posix/extra/termios.c).
 */
#ifndef _C23_TERMIOS_H
#define _C23_TERMIOS_H

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int	tcflag_t;
typedef unsigned char	cc_t;
typedef unsigned int	speed_t;

#define NCCS 32

struct termios {
	tcflag_t c_iflag;      /* input modes */
	tcflag_t c_oflag;      /* output modes */
	tcflag_t c_cflag;      /* control modes */
	tcflag_t c_lflag;      /* local modes */
	cc_t c_line;           /* line discipline (0 on Linux) */
	cc_t c_cc[NCCS];       /* control characters */
	speed_t c_ispeed;      /* input speed (Bxxx constant) */
	speed_t c_ospeed;      /* output speed (Bxxx constant) */
};

/* c_cc indices (x86-64 order; VSWTC is the x86 spelling of VSWTCH). */
#define VINTR    0
#define VQUIT    1
#define VERASE   2
#define VKILL    3
#define VEOF     4
#define VTIME    5
#define VMIN     6
#define VSWTC    7
#define VSTART   8
#define VSTOP    9
#define VSUSP    10
#define VEOL     11
#define VREPRINT 12
#define VDISCARD 13
#define VWERASE  14
#define VLNEXT   15
#define VEOL2    16

/* Control character defaults (kernel INIT_C_CC). */
#define _C23_VINTR_CH   0x03   /* ^C */
#define _C23_VQUIT_CH   0x1C   /* ^\ */
#define _C23_VERASE_CH  0x7F   /* DEL */
#define _C23_VKILL_CH   0x15   /* ^U */
#define _C23_VEOF_CH    0x04   /* ^D */
#define _C23_VSTART_CH  0x11   /* ^Q */
#define _C23_VSTOP_CH   0x13   /* ^S */
#define _C23_VSUSP_CH   0x1A   /* ^Z */
#define _C23_VREPRINT_CH 0x12  /* ^R */
#define _C23_VDISCARD_CH 0x0F  /* ^O */
#define _C23_VWERASE_CH 0x17   /* ^W */
#define _C23_VLNEXT_CH  0x16   /* ^V */
#define _C23_VEOL2_CH   0      /* disabled */

/* Input modes (c_iflag). */
#define IGNBRK 0x0001
#define BRKINT 0x0002
#define IGNPAR 0x0004
#define PARMRK 0x0008
#define INPCK  0x0010
#define ISTRIP 0x0020
#define INLCR  0x0040
#define IGNCR  0x0080
#define ICRNL  0x0100
#define IUCLC  0x0200
#define IXON   0x0400
#define IXANY  0x0800
#define IXOFF  0x1000
#define IMAXBEL 0x2000
#define IUTF8  0x4000

/* Output modes (c_oflag). */
#define OPOST  0x0001
#define OLCUC  0x0002
#define ONLCR  0x0004
#define OCRNL  0x0008
#define ONOCR  0x0010
#define ONLRET 0x0020
#define OFILL  0x0040
#define OFDEL  0x0080
#define NLDLY  0x0100
#define NL0    0x0000
#define NL1    0x0100
#define TABDLY 0x1800
#define TAB0   0x0000
#define TAB1   0x0800
#define TAB2   0x1000
#define TAB3   0x1800
#define CRDLY  0x0600
#define CR0    0x0000
#define CR1    0x0200
#define CR2    0x0400
#define CR3    0x0600
#define BSDLY  0x2000
#define BS0    0x0000
#define BS1    0x2000
#define FFDLY  0x8000
#define FF0    0x0000
#define FF1    0x8000
#define VTDLY  0x4000
#define VT0    0x0000
#define VT1    0x4000
#define XTABS  0x1800

/* Baud rates (c_cflag CBAUD field; also the speed_t values). */
#define B0       0x0000
#define B50      0x0001
#define B75      0x0002
#define B110     0x0003
#define B134     0x0004
#define B150     0x0005
#define B200     0x0006
#define B300     0x0007
#define B600     0x0008
#define B1200    0x0009
#define B1800    0x000a
#define B2400    0x000b
#define B4800    0x000c
#define B9600    0x000d
#define B19200   0x000e
#define B38400   0x000f
#define CBAUD    0x100f
#define CBAUDEX  0x1000
#define BOTHER   0x1000   /* c_ispeed/c_ospeed carry the real speed */
#define B57600   0x1001
#define B115200  0x1002
#define B230400  0x1003
#define B460800  0x1004
#define B500000  0x1005
#define B576000  0x1006
#define B921600  0x1007
#define B1000000 0x1008
#define B1152000 0x1009
#define B1500000 0x100a
#define B2000000 0x100b
#define B2500000 0x100c
#define B3000000 0x100d
#define B3500000 0x100e
#define B4000000 0x100f

/* Control modes (c_cflag). */
#define CS5     0x00000000
#define CS6     0x00000010
#define CS7     0x00000020
#define CS8     0x00000030
#define CSIZE   0x00000030
#define CSTOPB  0x00000040
#define CREAD   0x00000080
#define PARENB  0x00000100
#define PARODD  0x00000200
#define HUPCL   0x00000400
#define CLOCAL  0x00000800
#define CRTSCTS 0x80000000

/* Local modes (c_lflag). */
#define ISIG    0x0001
#define ICANON  0x0002
#define XCASE   0x0004
#define ECHO    0x0008
#define ECHOE   0x0010
#define ECHOK   0x0020
#define ECHONL  0x0040
#define NOFLSH  0x0080
#define TOSTOP  0x0100
#define ECHOCTL 0x0200
#define ECHOPRT 0x0400
#define ECHOKE  0x0800
#define FLUSHO  0x1000
#define PENDIN  0x4000
#define IEXTEN  0x8000

/* tcsetattr() optional_actions and the matching ioctl request codes. */
#define TCSANOW   0
#define TCSADRAIN 1
#define TCSAFLUSH 2
#define TCGETS    0x5401
#define TCSETS    0x5402
#define TCSETSW   0x5403
#define TCSETSF   0x5404

/* tcflush() queue selectors and tcflow() flow control actions. */
#define TCIFLUSH 0
#define TCOFLUSH 1
#define TCIOFLUSH 2
#define TCOOFF 0
#define TCOON  1
#define TCIOFF 2
#define TCION  3

struct winsize;   /* full type in <sys/ioctl.h> */

int tcgetattr(int fd, struct termios *termios_p);
int tcsetattr(int fd, int optional_actions, const struct termios *termios_p);
void cfmakeraw(struct termios *termios_p);
speed_t cfgetispeed(const struct termios *termios_p);
speed_t cfgetospeed(const struct termios *termios_p);
int cfsetispeed(struct termios *termios_p, speed_t speed);
int cfsetospeed(struct termios *termios_p, speed_t speed);

#ifdef __cplusplus
}
#endif

#endif /* !_C23_TERMIOS_H */

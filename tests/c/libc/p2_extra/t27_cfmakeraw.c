// FEATURES: libc.termios.cfmakeraw libc.termios.struct_termios libc.termios.ECHO libc.termios.ICANON
// cfmakeraw clears the line-discipline bits, selects 8-bit no-parity
// framing and sets VMIN=1/VTIME=0, preserving the other control bits.
#include <termios.h>

int main(void) {
	struct termios t;
	t.c_iflag = IGNBRK | BRKINT | ICRNL | IXON | INLCR | IUTF8;
	t.c_oflag = OPOST | ONLCR;
	t.c_lflag = ECHO | ICANON | ISIG | IEXTEN | ECHONL;
	t.c_cflag = CS7 | PARENB | CREAD | CLOCAL;
	t.c_cc[VMIN] = 0;
	t.c_cc[VTIME] = 5;

	cfmakeraw(&t);

	if (t.c_iflag & (IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON))
		return 1;
	if (t.c_oflag & OPOST)
		return 2;
	if (t.c_lflag & (ECHO | ECHONL | ICANON | ISIG | IEXTEN))
		return 3;
	if ((t.c_cflag & CSIZE) != CS8)
		return 4;
	if (t.c_cflag & PARENB)
		return 5;
	if (t.c_cc[VMIN] != 1 || t.c_cc[VTIME] != 0)
		return 6;
	if (!(t.c_cflag & CREAD) || !(t.c_cflag & CLOCAL))
		return 7;   /* unrelated control bits are preserved */
	if (!(t.c_iflag & IUTF8))
		return 8;   /* flags cfmakeraw does not touch are preserved */
	return 0;
}

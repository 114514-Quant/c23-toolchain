/* termios.c — tcgetattr(), tcsetattr(), cfmakeraw() and the speed helpers.
 * lean-c23 phase 2 (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * tcgetattr/tcsetattr are the TCGETS/TCSETS ioctl family (SYS_ioctl 16) on
 * the kernel struct termios, which <termios.h> mirrors byte for byte.
 *
 * The speed helpers work on the CBAUD bits of c_cflag: on Linux TCSETS
 * applies c_cflag, and that is the only field the tty driver looks at
 * (c_ispeed/c_ospeed only take effect with TCSETS2 + BOTHER).  Linux has a
 * single speed field, so the input speed always equals the output speed;
 * c_ospeed is kept in sync for callers that read it directly.
 */
#include <termios.h>
#include <errno.h>
#include <sys/ioctl.h>

int tcgetattr(int fd, struct termios *termios_p)
{
	return ioctl(fd, TCGETS, termios_p);
}

int tcsetattr(int fd, int optional_actions, const struct termios *termios_p)
{
	int request;

	switch (optional_actions) {
	case TCSANOW:   request = TCSETS;  break;
	case TCSADRAIN: request = TCSETSW; break;
	case TCSAFLUSH: request = TCSETSF; break;
	default:
		errno = EINVAL;
		return -1;
	}
	return ioctl(fd, request, (void *)termios_p);
}

void cfmakeraw(struct termios *termios_p)
{
	termios_p->c_iflag &= ~(unsigned)(IGNBRK | BRKINT | PARMRK | ISTRIP
	                                  | INLCR | IGNCR | ICRNL | IXON);
	termios_p->c_oflag &= ~(unsigned)OPOST;
	termios_p->c_lflag &= ~(unsigned)(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
	termios_p->c_cflag &= ~(unsigned)(CSIZE | PARENB);
	termios_p->c_cflag |= CS8;
	termios_p->c_cc[VMIN] = 1;
	termios_p->c_cc[VTIME] = 0;
}

speed_t cfgetispeed(const struct termios *termios_p)
{
	return cfgetospeed(termios_p);
}

speed_t cfgetospeed(const struct termios *termios_p)
{
	return termios_p->c_cflag & CBAUD;
}

int cfsetispeed(struct termios *termios_p, speed_t speed)
{
	/* POSIX: an input speed of 0 means "same as the output speed". */
	return speed ? cfsetospeed(termios_p, speed) : 0;
}

int cfsetospeed(struct termios *termios_p, speed_t speed)
{
	if (speed & ~CBAUD) {
		errno = EINVAL;
		return -1;
	}
	termios_p->c_cflag = (termios_p->c_cflag & ~CBAUD) | speed;
	termios_p->c_ospeed = speed;
	return 0;
}

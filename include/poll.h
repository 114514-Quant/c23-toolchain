/* <poll.h> — POSIX poll (phase 2, ELEC-500).
 * OWNER: task PH2-POSIX-TIME.
 *
 * struct pollfd and the event bits follow the Linux x86-64 kernel ABI
 * (8 bytes: int fd, short events, short revents), so the array can be
 * passed to poll(2) unchanged. */
#ifndef _POLL_H
#define _POLL_H

struct pollfd {
  int   fd;       /* file descriptor, or -1 to ignore this entry */
  short events;   /* requested events (POLL*)  */
  short revents;  /* returned events (POLL*)   */
};

typedef unsigned long nfds_t;

/* Event bits (Linux poll flags).  POLLIN/POLLOUT/POLLERR/POLLHUP/POLLNVAL
 * are returned in revents; POLLRDNORM/POLLWRNORM are synonyms of
 * POLLIN/POLLOUT on Linux. */
#define POLLIN      0x001
#define POLLPRI     0x002
#define POLLOUT     0x004
#define POLLERR     0x008
#define POLLHUP     0x010
#define POLLNVAL    0x020
#define POLLRDNORM  0x040
#define POLLRDBAND  0x080
#define POLLWRNORM  0x100
#define POLLWRBAND  0x200

/* Waits up to timeout milliseconds for an event on any of the nfds entries
 * (timeout -1: forever, 0: return immediately).  Entries with fd < 0 are
 * ignored and get revents = 0; an invalid descriptor gets POLLNVAL.
 * Returns the number of entries with nonzero revents, 0 on timeout, or -1
 * with errno set. */
int poll(struct pollfd *fds, nfds_t nfds, int timeout);

#endif /* !_POLL_H */

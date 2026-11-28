/*
 * Minimal newlib system-call stubs. The firmware does no file I/O; these
 * exist so newlib-nano links without "not implemented" warnings.
 * Replace _write if printf over the debug UART is ever wanted.
 */
#include <errno.h>
#include <sys/stat.h>

int _close(int fd)                          { (void)fd; errno = EBADF; return -1; }
int _lseek(int fd, int off, int whence)     { (void)fd; (void)off; (void)whence; errno = ESPIPE; return -1; }
int _read(int fd, char *buf, int len)       { (void)fd; (void)buf; (void)len; errno = EBADF; return -1; }
int _write(int fd, const char *buf, int len){ (void)fd; (void)buf; (void)len; errno = EBADF; return -1; }
int _fstat(int fd, struct stat *st)         { (void)fd; st->st_mode = S_IFCHR; return 0; }
int _isatty(int fd)                         { (void)fd; return 1; }

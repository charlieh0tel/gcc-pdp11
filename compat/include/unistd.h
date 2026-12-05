#ifndef _COMPAT_UNISTD_H_
#define _COMPAT_UNISTD_H_

#include <stddef.h>
#include <sys/types.h>

#define _POSIX_VERSION 198808L
#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#define F_OK 0
#define X_OK 1
#define W_OK 2
#define R_OK 4
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#define _SC_CLK_TCK 1
#define _SC_NPROCESSORS_ONLN 2
#define _SC_OPEN_MAX 3
#define _SC_PAGESIZE 4
#define _SC_PAGE_SIZE _SC_PAGESIZE

[[noreturn]] void _exit(int);
int access(const char *, int);
unsigned int alarm(unsigned int);
int brk(void *);
int chdir(const char *);
int chown(const char *, uid_t, gid_t);
int close(int);
char *crypt(const char *, const char *);
int dup(int);
int dup2(int, int);
int execl(const char *, const char *, ...);
int execle(const char *, const char *, ...);
int execlp(const char *, const char *, ...);
int execv(const char *, char *const[]);
int execve(const char *, char *const[], char *const[]);
int execvp(const char *, char *const[]);
pid_t fork(void);
int fsync(int);
int ftruncate(int, off_t);
char *getcwd(char *, size_t);
gid_t getegid(void);
uid_t geteuid(void);
gid_t getgid(void);
int gethostname(char *, int);
char *getlogin(void);
int getdtablesize(void);
int getopt(int, char *const[], const char *);
int getpagesize(void);
char *getpass(const char *);
/* Native getpgrp takes a process. POSIX takes none. */
#define getpgrp __compat_getpgrp
pid_t getpgrp(void);
/* Native getgroups fails for a size of 0. POSIX returns the count. */
#define getgroups __compat_getgroups
int getgroups(int, gid_t *);
pid_t getpid(void);
pid_t getppid(void);
uid_t getuid(void);
char *getwd(char *);
int isatty(int);
int link(const char *, const char *);
off_t lseek(int, off_t, int);
int nice(int);
int pause(void);
int pipe(int[2]);
ssize_t read(int, void *, size_t);
int readlink(const char *, char *, int);
int rmdir(const char *);
void *sbrk(int);
int setegid(gid_t);
int seteuid(uid_t);
int setgid(gid_t);
int setgroups(int, const gid_t *);
int setpgid(pid_t, pid_t);
int setpgrp(pid_t, pid_t);
pid_t tcgetpgrp(int);
int tcsetpgrp(int, pid_t);
int setuid(uid_t);
unsigned int sleep(unsigned int);
int symlink(const char *, const char *);
void sync(void);
long sysconf(int);
int truncate(const char *, off_t);
char *ttyname(int);
unsigned int ualarm(unsigned int, unsigned int);
int unlink(const char *);
/* Native usleep takes a long and returns nothing. */
#define usleep __compat_usleep
int usleep(useconds_t);
pid_t vfork(void);
ssize_t write(int, const void *, size_t);

extern char **environ;
extern char *optarg;
extern int opterr, optind, optopt;

#endif

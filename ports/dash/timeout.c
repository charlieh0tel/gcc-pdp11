/*
 * Run a command for the smoosh tests on the guest, as the suite's timeout script
 * does on a host. Usage: timeout SECONDS MARKER COMMAND [ARG...]
 *
 * The command runs in its own process group, without a controlling terminal, so
 * that an interactive shell cannot take the console. After it exits, or after
 * SECONDS, the whole group is killed. On a timeout, MARKER is created. The exit
 * status is the command's, or 128 plus the signal that killed it.
 */
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>

#define SIGNAL_STATUS_BASE 128
#define EXEC_FAILED_STATUS 127

static volatile int timed_out;
static pid_t child;

/* BSD restarts wait after a signal, so the handler does the killing. */
static void on_alarm(int signo) {
  (void)signo;
  timed_out = 1;
  killpg(child, SIGKILL);
  kill(child, SIGKILL);
}

int main(int argc, char **argv) {
  int fd, status;
  pid_t pid;

  if (argc < 4) {
    fprintf(stderr, "usage: timeout SECONDS MARKER COMMAND [ARG...]\n");
    return 2;
  }
  pid = child = fork();
  if (pid < 0) {
    perror("fork");
    return 2;
  }
  if (pid == 0) {
    fd = open("/dev/tty", O_RDWR);
    if (fd >= 0) {
      ioctl(fd, TIOCNOTTY, 0);
      close(fd);
    }
    setpgid(0, 0);
    execv(argv[3], argv + 3);
    perror(argv[3]);
    _exit(EXEC_FAILED_STATUS);
  }
  signal(SIGALRM, on_alarm);
  alarm(atoi(argv[1]));
  while (waitpid(pid, &status, 0) != pid)
    continue;
  alarm(0);
  killpg(pid, SIGKILL);
  if (timed_out) {
    fd = open(argv[2], O_WRONLY | O_CREAT, 0644);
    if (fd >= 0)
      close(fd);
  }
  if (WIFSIGNALED(status))
    return SIGNAL_STATUS_BASE + WTERMSIG(status);
  return WEXITSTATUS(status);
}

#ifndef _COMPAT_SYS_SOCKET_H_
#define _COMPAT_SYS_SOCKET_H_

#include <sys/types.h>
#include_next <sys/socket.h>

typedef int socklen_t;

int accept(int, struct sockaddr *, int *);
int bind(int, const struct sockaddr *, int);
int connect(int, const struct sockaddr *, int);
int getpeername(int, struct sockaddr *, int *);
int getsockname(int, struct sockaddr *, int *);
int getsockopt(int, int, int, void *, int *);
int listen(int, int);
int recv(int, void *, int, int);
int recvfrom(int, void *, int, int, struct sockaddr *, int *);
int send(int, const void *, int, int);
int sendto(int, const void *, int, int, const struct sockaddr *, int);
int setsockopt(int, int, int, const void *, int);
int shutdown(int, int);
int socket(int, int, int);
int socketpair(int, int, int, int[2]);

#endif

/* Native inet_makeaddr returns a pointer to a static in_addr, not the hidden
   pointer GCC uses. lib/wrap.c adapts it. */
#ifndef _COMPAT_ARPA_INET_H_
#define _COMPAT_ARPA_INET_H_

#include <sys/types.h>
#include <netinet/in.h>

#define inet_makeaddr __compat_inet_makeaddr

unsigned long inet_addr(const char *);
long inet_lnaof(struct in_addr);
struct in_addr inet_makeaddr(long, long);
long inet_netof(struct in_addr);
unsigned long inet_network(const char *);
char *inet_ntoa(struct in_addr);

#endif

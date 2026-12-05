#ifndef _COMPAT_NETDB_H_
#define _COMPAT_NETDB_H_

#include <sys/types.h>

#define gethostbyname __native_gethostbyname
#define gethostbyaddr __native_gethostbyaddr
#define gethostent __native_gethostent
#define getnetbyname __native_getnetbyname
#define getnetbyaddr __native_getnetbyaddr
#define getnetent __native_getnetent
#define getservbyname __native_getservbyname
#define getservbyport __native_getservbyport
#define getservent __native_getservent
#define getprotobyname __native_getprotobyname
#define getprotobynumber __native_getprotobynumber
#define getprotoent __native_getprotoent
#include_next <netdb.h>
#undef gethostbyname
#undef gethostbyaddr
#undef gethostent
#undef getnetbyname
#undef getnetbyaddr
#undef getnetent
#undef getservbyname
#undef getservbyport
#undef getservent
#undef getprotobyname
#undef getprotobynumber
#undef getprotoent

/* Native netdb.h declares gethostent, which libc lacks. */
struct hostent *gethostbyaddr(const char *, int, int);
struct hostent *gethostbyname(const char *);
struct netent *getnetbyaddr(long, int);
struct netent *getnetbyname(const char *);
struct netent *getnetent(void);
struct protoent *getprotobyname(const char *);
struct protoent *getprotobynumber(int);
struct protoent *getprotoent(void);
struct servent *getservbyname(const char *, const char *);
struct servent *getservbyport(int, const char *);
struct servent *getservent(void);

#endif

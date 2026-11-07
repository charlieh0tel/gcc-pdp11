/* Native <netinet/in.h> repeats the declarations that <machine/machparam.h> has. */
#ifndef _COMPAT_NETINET_IN_H_
#define _COMPAT_NETINET_IN_H_

#include <machine/machparam.h>

#define ntohs __native_ntohs
#define htons __native_htons
#define ntohl __native_ntohl
#define htonl __native_htonl
#include_next <netinet/in.h>
#undef ntohs
#undef htons
#undef ntohl
#undef htonl

#endif

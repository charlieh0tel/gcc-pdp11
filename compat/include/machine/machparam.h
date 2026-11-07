/* Native <machine/machparam.h> declares the byte order functions with no prototypes,
   which C23 reads as taking no arguments. */
#ifndef _COMPAT_MACHINE_MACHPARAM_H_
#define _COMPAT_MACHINE_MACHPARAM_H_

#include <sys/types.h>

#define ntohs __native_ntohs
#define htons __native_htons
#define ntohl __native_ntohl
#define htonl __native_htonl
#include_next <machine/machparam.h>
#undef ntohs
#undef htons
#undef ntohl
#undef htonl

unsigned short ntohs(unsigned short);
unsigned short htons(unsigned short);
unsigned long ntohl(unsigned long);
unsigned long htonl(unsigned long);

#endif

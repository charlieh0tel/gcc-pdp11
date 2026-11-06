/* Native functions that return a structure leave a pointer to a static copy in
   r0. GCC callers pass a hidden result pointer, so declare the native functions as
   returning a pointer and copy the result. */

#include <arpa/inet.h>
#include <ndbm.h>

extern datum *native_dbm_fetch(DBM *, datum) __asm__("_dbm_fetch");
extern datum *native_dbm_firstkey(DBM *) __asm__("_dbm_firstkey");
extern datum *native_dbm_nextkey(DBM *) __asm__("_dbm_nextkey");
extern struct in_addr *native_inet_makeaddr(long, long)
    __asm__("_inet_makeaddr");

datum dbm_fetch(DBM *database, datum key) {
  return *native_dbm_fetch(database, key);
}

datum dbm_firstkey(DBM *database) { return *native_dbm_firstkey(database); }

datum dbm_nextkey(DBM *database) { return *native_dbm_nextkey(database); }

struct in_addr inet_makeaddr(long net, long host) {
  return *native_inet_makeaddr(net, host);
}

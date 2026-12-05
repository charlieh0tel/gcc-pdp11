/* Native dbm_fetch, dbm_firstkey, and dbm_nextkey return a pointer to a static
   datum, not the hidden pointer GCC uses. lib/wrap.c adapts them. */
#ifndef _COMPAT_NDBM_H_
#define _COMPAT_NDBM_H_

#include <sys/types.h>

#define dbm_open __native_dbm_open
#define dbm_close __native_dbm_close
#define dbm_fetch __native_dbm_fetch
#define dbm_firstkey __native_dbm_firstkey
#define dbm_nextkey __native_dbm_nextkey
#define dbm_forder __native_dbm_forder
#define dbm_delete __native_dbm_delete
#define dbm_store __native_dbm_store
#include_next <ndbm.h>
#undef dbm_open
#undef dbm_close
#undef dbm_fetch
#undef dbm_firstkey
#undef dbm_nextkey
#undef dbm_forder
#undef dbm_delete
#undef dbm_store

#define dbm_fetch __compat_dbm_fetch
#define dbm_firstkey __compat_dbm_firstkey
#define dbm_nextkey __compat_dbm_nextkey

DBM *dbm_open(const char *, int, int);
void dbm_close(DBM *);
datum dbm_fetch(DBM *, datum);
datum dbm_firstkey(DBM *);
datum dbm_nextkey(DBM *);
long dbm_forder(DBM *, datum);
int dbm_delete(DBM *, datum);
int dbm_store(DBM *, datum, datum, int);

#endif

/* Calls between abi_main.c and abi_lib.c, in K&R C for both compilers. */

struct pair {
	int a;
	int b;
};

struct big {
	int v[6];
	long l;
};

extern int lib_args();
extern long lib_lret();
extern unsigned long lib_ulret();
extern char lib_cret();
extern char *lib_pret();
extern int lib_regs();
extern int lib_call();
extern long lib_lcall();
extern double lib_dcall();
extern int lib_sort();
extern long lib_lmul();
extern long lib_ldiv();
extern long lib_lmod();
extern long lib_lshl();
extern long lib_lshr();
extern unsigned long lib_uldiv();
extern double lib_dadd();
extern float lib_fhalf();
extern int lib_dargs();
extern double lib_dregs();
extern long lib_dtol();
extern int lib_dtoi();
extern double lib_ltod();
extern int lib_dfmt();
extern int lib_ifmt();
extern struct pair lib_pair();
extern struct big lib_big();
extern int lib_parg();
extern int lib_barg();

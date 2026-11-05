/* Bit-fields wider than or spanning a 16-bit word. */

struct s32 { long a : 12; long b : 20; };
struct u32 { unsigned long a : 4; unsigned long b : 24; unsigned long c : 4; };
struct w20 { unsigned long a : 20; unsigned long b : 12; };
struct l52 { long long a : 12; long long b : 52; };
struct l40 {
	unsigned long long a : 8;
	unsigned long long b : 40;
	unsigned long long c : 16;
};

/* Whole values at unaligned offsets, which have ordinary value layout. */
struct __attribute__ ((packed)) pl { char c; long v; };
struct __attribute__ ((packed)) pll { char c; long long v; };
struct p32 { unsigned half : 16; unsigned long whole : 32 __attribute__ ((packed)); };

extern long get_pl();
extern void set_pl();
extern long long get_pll();
extern void set_pll();
extern unsigned long get_p32();
extern void set_p32();
extern long get_s32b();
extern void set_s32b();
extern unsigned long get_u32b();
extern void set_u32b();
extern unsigned long get_w20a();
extern void set_w20a();
extern long long get_l52b();
extern void set_l52b();
extern unsigned long long get_l40b();
extern void set_l40b();

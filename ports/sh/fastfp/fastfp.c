/* Fast software double precision for SH4 chips without an FPU.

   Results are correctly rounded (nearest, ties to even). The common cases
   are handled here; anything with infinities, NaNs or subnormal numbers goes
   to libgcc's original routines, which the build renames to slow_*.

   Division uses the reciprocal method of Moller and Granlund, "Improved
   division by invariant integers" (2011). */
#include <stdint.h>

typedef uint32_t u32;
typedef uint64_t u64;

#ifdef __sh__
# define NAME(x) __asm__("___" #x)
# define SLOW(x) __asm__("_slow_" #x)
static inline void umull(u32 a, u32 b, u32 *h, u32 *l)
{
    u32 hi, lo;
    __asm__("dmulu.l %2, %3\n\tsts mach, %0\n\tsts macl, %1"
        : "=r"(hi), "=r"(lo) : "r"(a), "r"(b) : "mach", "macl");
    *h = hi;
    *l = lo;
}
static inline u32 umulh(u32 a, u32 b)
{
    u32 hi;
    __asm__("dmulu.l %1, %2\n\tsts mach, %0"
        : "=r"(hi) : "r"(a), "r"(b) : "mach", "macl");
    return hi;
}
#else   /* for testing on a PC */
# define NAME(x) __asm__("fast_" #x)
# define SLOW(x) __asm__("slow_" #x)
static inline void umull(u32 a, u32 b, u32 *h, u32 *l)
{
    u64 p = (u64)a * b;
    *h = p >> 32;
    *l = p;
}
static inline u32 umulh(u32 a, u32 b) { return ((u64)a * b) >> 32; }
#endif

#define HI(x) ((u32)((x) >> 32))
#define LO(x) ((u32)(x))
#define MAKE(h, l) (((u64)(h) << 32) | (l))
#define SIGN 0x80000000u

u64 slow_add(u64, u64) SLOW(adddf3);
u64 slow_mul(u64, u64) SLOW(muldf3);
u64 slow_div(u64, u64) SLOW(divdf3);

/* ---- addition ---- */

static inline int clz_(u32 x)
{
    int n = 0;
    if(!(x & 0xffff0000)) { n = 16; x <<= 16; }
    if(!(x & 0xff000000)) { n += 8; x <<= 8; }
    if(!(x & 0xf0000000)) { n += 4; x <<= 4; }
    if(!(x & 0xc0000000)) { n += 2; x <<= 2; }
    return n + !(x & 0x80000000);
}

static u64 add_core(u32 ah, u32 al, u32 bh, u32 bl)
{
    u32 a = ah & ~SIGN, b = bh & ~SIGN, h, l, mh, ml, sticky, t;
    int e, d;
    if(a < b || (a == b && al < bl)) {
        t = ah; ah = bh; bh = t;
        t = al; al = bl; bl = t;
        t = a; a = b; b = t;
    }
    e = a >> 20;
    if(e == 2047) return slow_add(MAKE(ah, al), MAKE(bh, bl));
    if(b < 0x00100000) {
        if((b | bl) == 0 && a >= 0x00100000) return MAKE(ah, al);
        return slow_add(MAKE(ah, al), MAKE(bh, bl));
    }
    d = e - (int)(b >> 20);
    if(d > 55) return MAKE(ah, al);

    /* mantissas with three extra low bits: guard, round, sticky */
    h = (((a & 0xfffff) | 0x100000) << 3) | (al >> 29);
    l = al << 3;
    mh = (((b & 0xfffff) | 0x100000) << 3) | (bl >> 29);
    ml = bl << 3;
    if(d) {
        if(d < 32) {
            sticky = ml << (32 - d);
            ml = (ml >> d) | (mh << (32 - d));
            mh >>= d;
        } else {
            sticky = ml;
            if(d > 32) {
                sticky |= mh << (64 - d);
                ml = mh >> (d - 32);
            } else ml = mh;
            mh = 0;
        }
        ml |= sticky != 0;
    }

    if(!((ah ^ bh) & SIGN)) {
        l += ml;
        h += mh + (l < ml);
        if(h & 0x01000000) {
            l = (l >> 1) | (h << 31) | (l & 1);
            h >>= 1;
            if(++e == 2047) return MAKE((ah & SIGN) | 0x7ff00000, 0);
        }
    } else {
        t = l < ml;
        l -= ml;
        h -= mh + t;
        if(!(h & 0x00800000)) {
            int n;
            if(h) {
                n = clz_(h) - 8;
                h = (h << n) | (l >> (32 - n));
                l <<= n;
            } else {
                if(!l) return 0;
                n = clz_(l) + 24;
                if(n >= 32) { h = l << (n - 32); l = 0; }
                else { h = l >> (32 - n); l <<= n; }
            }
            e -= n;
            if(e <= 0) return slow_add(MAKE(ah, al), MAKE(bh, bl));
        }
    }
    t = l & 7;
    l = (l >> 3) | (h << 29);
    h = (h >> 3) - 0x100000 + ((u32)e << 20);
    if(t > 4 || (t == 4 && (l & 1))) if(++l == 0) h++;
    return MAKE(h | (ah & SIGN), l);
}

u64 f_add(u64 a, u64 b) NAME(adddf3);
u64 f_add(u64 a, u64 b) { return add_core(HI(a), LO(a), HI(b), LO(b)); }
u64 f_sub(u64 a, u64 b) NAME(subdf3);
u64 f_sub(u64 a, u64 b)
{
    return add_core(HI(a), LO(a), HI(b) ^ SIGN, LO(b));
}

/* ---- multiplication ---- */

/* Rounds a value with its top bit at bit 63 (or 62) and packs it. */
static inline u64 pack(u32 sign, int e, u32 h, u32 l, u32 sticky)
{
    u32 t;
    if(!(h & SIGN)) { h = (h << 1) | (l >> 31); l <<= 1; e--; }
    t = l & 0x7ff;
    l = (l >> 11) | (h << 21);
    h = (h >> 11) - 0x100000 + ((u32)e << 20);
    if(t > 0x400 || (t == 0x400 && (sticky || (l & 1)))) if(++l == 0) h++;
    return MAKE(h | sign, l);
}

u64 f_mul(u64 a, u64 b) NAME(muldf3);
u64 f_mul(u64 a, u64 b)
{
    u32 ah = HI(a), al = LO(a), bh = HI(b), bl = LO(b);
    u32 sign = (ah ^ bh) & SIGN, h, l, m, n, x, y, t;
    int ea = (ah >> 20) & 0x7ff, eb = (bh >> 20) & 0x7ff, e;
    if((u32)(ea - 1) >= 2046 || (u32)(eb - 1) >= 2046) {
        if(ea != 2047 && eb != 2047
                && (!((ah << 1) | al) || !((bh << 1) | bl)))
            return MAKE(sign, 0);
        return slow_mul(a, b);
    }
    e = ea + eb - 1022;
    if(e <= 1 || e >= 2046) return slow_mul(a, b);
    ah = (((ah & 0xfffff) | 0x100000) << 11) | (al >> 21);
    al <<= 11;
    bh = (((bh & 0xfffff) | 0x100000) << 11) | (bl >> 21);
    bl <<= 11;
    if(!(al | bl)) {                 /* both short: one product is enough */
        umull(ah, bh, &h, &l);
        return pack(sign, e, h, l, 0);
    }
    umull(al, bl, &m, &n);
    umull(al, bh, &x, &y);
    m += y;
    x += m < y;                      /* cannot carry out */
    umull(ah, bl, &t, &y);
    m += y;
    t += m < y;
    umull(ah, bh, &h, &l);
    l += x;
    h += l < x;
    l += t;
    h += l < t;
    return pack(sign, e, h, l, m | n);
}

/* ---- division ---- */

#include "recip_table.h"             /* floor((2^24-2^14+2^9)/i), i>=512 */

/* floor((2^64 - 1) / d) - 2^32 for d with its top bit set */
static inline u32 reciprocal(u32 d)
{
    u32 v0 = recip_table[(d >> 22) - 512], d21 = (d >> 11) + 1;
    u32 d31 = (d >> 1) + (d & 1), v1, v2, e, h, l;
    v1 = (v0 << 4) - umulh(v0 * v0, d21) - 1;
    e = -(v1 * d31);
    if(d & 1) e += v1 >> 1;
    v2 = (v1 << 15) + (umulh(v1, e) >> 1);
    umull(v2, d, &h, &l);
    l += d;
    h += (l < d) + d;
    return v2 - h;
}

/* Divides (u2,u1,0) by (d1,d0); the remainder comes back in u2,u1. */
static inline u32 div_3by2(u32 *u2, u32 *u1, u32 d1, u32 d0, u32 v)
{
    u32 q1, q0, r1, r0, t1, t0, c;
    umull(v, *u2, &q1, &q0);
    q0 += *u1;
    q1 += *u2 + (q0 < *u1);
    r1 = *u1 - q1 * d1;
    umull(d0, q1, &t1, &t0);
    r0 = -t0;
    r1 -= t1 + (t0 != 0);
    c = r0 < d0;
    r0 -= d0;
    r1 -= d1 + c;
    q1++;
    if(r1 >= q0) {
        q1--;
        r0 += d0;
        r1 += d1 + (r0 < d0);
    }
    if(r1 > d1 || (r1 == d1 && r0 >= d0)) {
        q1++;
        c = r0 < d0;
        r0 -= d0;
        r1 -= d1 + c;
    }
    *u2 = r1;
    *u1 = r0;
    return q1;
}

u64 f_div(u64 a, u64 b) NAME(divdf3);
u64 f_div(u64 a, u64 b)
{
    u32 ah = HI(a), al = LO(a), bh = HI(b), bl = LO(b);
    u32 sign = (ah ^ bh) & SIGN, v, p, t1, t0, h, l;
    int ea = (ah >> 20) & 0x7ff, eb = (bh >> 20) & 0x7ff, e;
    if((u32)(ea - 1) >= 2046 || (u32)(eb - 1) >= 2046) {
        if((u32)(eb - 1) < 2046 && !((ah << 1) | al)) return MAKE(sign, 0);
        return slow_div(a, b);
    }
    e = ea - eb + 1023;
    if(e <= 1 || e >= 2046) return slow_div(a, b);
    /* dividend one bit lower, so that it is always below the divisor */
    ah = (((ah & 0xfffff) | 0x100000) << 10) | (al >> 22);
    al <<= 10;
    bh = (((bh & 0xfffff) | 0x100000) << 11) | (bl >> 21);
    bl <<= 11;

    v = reciprocal(bh);
    if(bl) {                         /* refine it for a two-word divisor */
        p = bh * v + bl;
        if(p < bl) {
            v--;
            if(p >= bh) { v--; p -= bh; }
            p -= bh;
        }
        umull(v, bl, &t1, &t0);
        p += t1;
        if(p < t1) {
            v--;
            if(p > bh || (p == bh && t0 >= bl)) v--;
        }
    }
    h = div_3by2(&ah, &al, bh, bl, v);
    l = div_3by2(&ah, &al, bh, bl, v);
    return pack(sign, e, h, l, ah | al);
}

/* ---- comparisons ---- */

static inline int is_nan(u32 h, u32 l)
{
    return (h << 1) > 0xffe00000u || ((h << 1) == 0xffe00000u && l);
}

/* -1, 0 or 1; nan when they cannot be ordered */
static inline int compare(u64 a, u64 b, int nan)
{
    u32 ah = HI(a), al = LO(a), bh = HI(b), bl = LO(b);
    if(is_nan(ah, al) || is_nan(bh, bl)) return nan;
    if((ah ^ bh) & SIGN) {
        if(!(((ah | bh) << 1) | al | bl)) return 0;
        return ah & SIGN ? -1 : 1;
    }
    if(ah == bh && al == bl) return 0;
    if(ah < bh || (ah == bh && al < bl)) return ah & SIGN ? 1 : -1;
    return ah & SIGN ? -1 : 1;
}

int f_eq(u64 a, u64 b) NAME(eqdf2);
int f_eq(u64 a, u64 b) { return compare(a, b, 1); }
int f_ne(u64 a, u64 b) NAME(nedf2);
int f_ne(u64 a, u64 b) { return compare(a, b, 1); }
int f_lt(u64 a, u64 b) NAME(ltdf2);
int f_lt(u64 a, u64 b) { return compare(a, b, 1); }
int f_le(u64 a, u64 b) NAME(ledf2);
int f_le(u64 a, u64 b) { return compare(a, b, 1); }
int f_gt(u64 a, u64 b) NAME(gtdf2);
int f_gt(u64 a, u64 b) { return compare(a, b, -1); }
int f_ge(u64 a, u64 b) NAME(gedf2);
int f_ge(u64 a, u64 b) { return compare(a, b, -1); }

/* ---- integers ---- */

u64 f_fromint(int i) NAME(floatsidf);
u64 f_fromint(int i)
{
    u32 s = i & SIGN, m = s ? -(u32)i : (u32)i;
    int n;
    if(!m) return 0;
    n = clz_(m);
    m <<= n;                         /* top bit at 31: value 2^(31-n) */
    return MAKE(s | ((u32)(1023 + 31 - n) << 20) | ((m >> 11) & 0xfffff),
        m << 21);
}

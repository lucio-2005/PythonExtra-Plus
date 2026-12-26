/* Compares fastfp.c with the PC's floating-point hardware, bit by bit.
   gcc -O2 -I. fptest.c fastfp.c -o /tmp/fptest && /tmp/fptest */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef uint64_t u64;
#define F(n) u64 n(u64, u64); int c_##n(u64, u64);
u64 fast_adddf3(u64, u64), fast_subdf3(u64, u64), fast_muldf3(u64, u64),
    fast_divdf3(u64, u64), fast_floatsidf(int);
int fast_eqdf2(u64, u64), fast_ltdf2(u64, u64), fast_ledf2(u64, u64),
    fast_gtdf2(u64, u64), fast_gedf2(u64, u64), fast_nedf2(u64, u64);
static double D(u64 x) { double d; memcpy(&d, &x, 8); return d; }
static u64 U(double d) { u64 x; memcpy(&x, &d, 8); return x; }
static long slow;
u64 slow_adddf3(u64 a, u64 b) { slow++; return U(D(a) + D(b)); }
u64 slow_muldf3(u64 a, u64 b) { slow++; return U(D(a) * D(b)); }
u64 slow_divdf3(u64 a, u64 b) { slow++; return U(D(a) / D(b)); }
static u64 s = 88172645463325252ull;
static u64 rnd(void) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; }
static u64 number(void)
{
    u64 m = rnd() & 0xfffffffffffffull, r = rnd();
    int e;
    switch(r & 7) {                  /* awkward mantissas */
        case 0: m = 0; break;
        case 1: m = 0xfffffffffffffull; break;
        case 2: m &= ~0ull << (rnd() % 52); break;
        case 3: m |= ~(~0ull << (rnd() % 52)); break;
        case 4: m &= 0xfffff00000000ull; break;
    }
    switch((r >> 3) & 15) {
        case 0: e = rnd() & 2047; break;
        case 1: e = 0; if(r & 256) m = 0; break;
        case 2: e = 1023; break;
        case 3: e = 1 + rnd() % 60; break;
        case 4: e = 2046 - rnd() % 60; break;
        default: e = 1023 - 30 + rnd() % 60;
    }
    return (rnd() << 63) | ((u64)(e & 2047) << 52) | m;
}
static int same(u64 a, u64 b)
{
    return a == b || (D(a) != D(a) && D(b) != D(b));
}
int main(void)
{
    long bad = 0, n = 300000000;
    for(long i = 0; i < n && bad < 10; i++) {
        u64 a = number(), b = number(), w, g;
        if((i & 7) == 0) b = a ^ (rnd() & 7) ^ (rnd() << 63);
        const char *op = 0;
        double x = D(a), y = D(b);
#define T(name, got, want) if(!same(g = got, w = want)) op = name;
        T("+", fast_adddf3(a, b), U(x + y))
        T("-", fast_subdf3(a, b), U(x - y))
        T("*", fast_muldf3(a, b), U(x * y))
        T("/", fast_divdf3(a, b), U(x / y))
        T("int", fast_floatsidf((int)a), U((double)(int)a))
        if((fast_eqdf2(a, b) == 0) != (x == y)) op = "==";
        if((fast_nedf2(a, b) != 0) != (x != y)) op = "!=";
        if((fast_ltdf2(a, b) < 0) != (x < y)) op = "<";
        if((fast_ledf2(a, b) <= 0) != (x <= y)) op = "<=";
        if((fast_gtdf2(a, b) > 0) != (x > y)) op = ">";
        if((fast_gedf2(a, b) >= 0) != (x >= y)) op = ">=";
        if(op) {
            bad++;
            printf("%s  %016llx %016llx: got %016llx want %016llx\n", op,
                (long long)a, (long long)b, (long long)g, (long long)w);
        }
    }
    printf("%ld cases, %ld wrong\n", n, bad);
    return bad != 0;
}

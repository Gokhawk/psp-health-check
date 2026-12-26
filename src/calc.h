/* deterministic work: the same bits on every healthy IEEE machine; expected values come from the PC (expect.c) */
#include <string.h>
#include <math.h>
static __attribute__((noinline)) unsigned calc_int(void)
{
    unsigned x = 2463534242u, s = 0;
    for (int i = 0; i < 2000000; i++) {
        x ^= x << 13; x ^= x >> 17; x ^= x << 5;
        s = (s << 7 | s >> 25) + x * 2654435761u + x / ((s & 1023) + 1);
    }
    return s;
}
static __attribute__((noinline)) unsigned calc_float(void)
{
    volatile float seed = 1.2345f;
    float a = seed, b = 0.777f;
    unsigned s = 0, u;
    for (int i = 0; i < 1000000; i++) {
        float p = a * b, q = p + 1.5f;
        a = sqrtf(q) + (float)(i & 255) / q;
        b = a / (b + 2.25f);
        memcpy(&u, &a, 4);
        s = (s << 5 | s >> 27) ^ u;
    }
    return s;
}

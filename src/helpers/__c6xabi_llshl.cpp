// Spec: SPRAB89A 8.2, __c6xabi_llshl - uint64 x << y. TI's compilers (cl6x 8.2.2, 8.3.13, 8.5.0) call it for a long long
// shifted by a variable count; RTS6x 1.10 had none, so their objects did not link (RTS6x 1.11, 2026-12-16).
// A count of 64 or more gives what TI's runtime gives: 0, or for the signed right shift the sign in every bit.

extern "C" unsigned long long __c6xabi_llshl(unsigned long long x, unsigned y)
{
    const unsigned lo = (unsigned)x, hi = (unsigned)(x >> 32);
    if (y == 0) return x;
    if (y < 32) return ((unsigned long long)((hi << y) | (lo >> (32 - y))) << 32) | (unsigned)(lo << y);
    if (y < 64) return (unsigned long long)(lo << (y - 32)) << 32;
    return 0;
}

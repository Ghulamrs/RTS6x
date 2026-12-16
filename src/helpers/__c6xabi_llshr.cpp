// Spec: SPRAB89A 8.2, __c6xabi_llshr - int64 x >> y, the sign copied in. TI's compilers (cl6x 8.2.2, 8.3.13, 8.5.0) call it for a long long
// shifted by a variable count; RTS6x 1.10 had none, so their objects did not link (RTS6x 1.11, 2026-12-16).
// A count of 64 or more gives what TI's runtime gives: 0, or for the signed right shift the sign in every bit.

extern "C" long long __c6xabi_llshr(long long x, unsigned y)
{
    const unsigned lo = (unsigned)x;
    const int hi = (int)(x >> 32);
    const unsigned sign = (unsigned)(hi >> 31);
    unsigned rhi, rlo;
    if (y == 0) return x;
    if (y < 32) { rhi = (unsigned)(hi >> y); rlo = (lo >> y) | ((unsigned)hi << (32 - y)); }
    else if (y < 64) { rhi = sign; rlo = (unsigned)(hi >> (y - 32)); }
    else rhi = rlo = sign;
    return (long long)(((unsigned long long)rhi << 32) | rlo);
}

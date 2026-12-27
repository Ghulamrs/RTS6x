// Spec: ISO C 7.12.6.7 log and F.9.3.7: ln x, within an ulp.
// On the C674x LogarithmNatural.s does this; there it is the reference (make reference).
#if defined(RTS6X_REFERENCE) || !defined(__TMS320C6X__)

#include "Logarithm.h"

namespace rts6x {

double Logarithm::natural(double x)
{
    // Positive, normal and finite on the high word alone: the kernel straight away.
    union { double d; unsigned w[2]; } v;
    v.d = x;
    double lo;
    // The kernel's result is held before lo is read: in `kernel(x, lo) + lo` the order of evaluation is
    // unspecified, and a compiler that reads lo first (cpp11 for x86-64 does) adds an unset lo.
    double hi;
    if (v.w[1] - 0x00100000u < 0x7FE00000u) { hi = kernel(x, lo); return hi + lo; }
    return naturalSpecial(x);
}

}  // namespace rts6x

#endif

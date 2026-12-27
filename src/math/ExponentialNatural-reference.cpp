// Spec: ISO C 7.12.6.1 exp, F.9.3.1; 7.12.1 for the range errors past ln(DBL_MAX) and below the
// least subnormal.
// On the C674x ExponentialNatural.s does this; there it is the reference (make reference).
#if defined(RTS6X_REFERENCE) || !defined(__TMS320C6X__)

#include "Exponential.h"
#include "ExpKernel.h"

namespace rts6x {

double Exponential::natural(double x)
{
    // 2^-54 <= |x| < 704, where e^x is normal: one test of the high word, then no other.
    union { double d; unsigned w[2]; } v;
    v.d = x;
    unsigned top = v.w[1] & 0x7FFFFFFFu;
    if (top - 0x3C900000u < 0x03F60000u) {
        double h, l;
        int k = ExpKernel::evaluate(x, 0.0, h, l);
        v.d = h + l;
        v.w[1] += (unsigned)k << 20;
        return v.d;
    }
    return special(x);
}

}  // namespace rts6x

#endif

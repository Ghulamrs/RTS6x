// Spec: ISO C 7.12.6.7 log and F.9.3.7 - where LogarithmNatural has no answer: the special values, and a
// subnormal by the kernel.

#include "Logarithm.h"

namespace rts6x {

double Logarithm::naturalSpecial(double x)
{
    double lo;
    if (special(x, lo)) return lo;
    // Held before lo is read: the order of evaluation in one expression is unspecified.
    double hi = kernel(x, lo);
    return hi + lo;
}

}  // namespace rts6x

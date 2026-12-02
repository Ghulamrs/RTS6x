// Spec: ISO C99 7.12.1/4-5 - a float function's result too large for a float is a range error (ERANGE) and the
// infinity; one too small may be, and here is when nothing of it is left, a nonzero result rounded to a zero.

#include <errno.h>
#include "FloatMath.h"
#include "MathBits.h"
#include "../misc/ErrorNumber.h"

namespace rts6x {

float FloatMath::narrow(double r)
{
    float f = (float)r;
    unsigned m = bits(f) & 0x7FFFFFFFu;
    if (m == 0x7F800000u) {
        if (MathBits::isFinite(MathBits::of(r))) ErrorNumber::set(ERANGE);
    } else if (m == 0 && !MathBits::isZero(MathBits::of(r))) {
        ErrorNumber::set(ERANGE);
    }
    return f;
}

}  // namespace rts6x

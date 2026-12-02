// Spec: ISO C99 7.12.6.2 exp2f and F.9.3.2. Below 2^8 in magnitude: n the integer nearest 128 x and 2^x =
// 2^(n/128) e^((x - n/128) ln2), x - n/128 exact, by FloatMath's kernel - so a whole x gives its power of two
// exactly. Past 2^8, an infinity or a NaN, exp2's; a result past the largest float, or a nonzero one rounded to zero,
// a range error (ERANGE).
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float exp2f(float x)
{
    if (!FloatMath::below(FloatMath::bits(x), 8)) return FloatMath::narrow(exp2(x));
    double d = x;
    union { double d; int w[2]; } s;
    s.d = d * 128.0 + 6755399441055744.0;
    double nd = s.d - 6755399441055744.0;
    return FloatMath::narrow(FloatMath::power(s.w[0], (d - nd * 0.0078125) * 6.9314718055994531e-01));
}

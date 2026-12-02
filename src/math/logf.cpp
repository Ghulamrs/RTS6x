// Spec: ISO C99 7.12.6.7 logf and F.9.3.7. For a positive normal x = 2^e m, ln x = e ln2 + ln m by FloatMath's
// kernel; zeros (a pole error), negatives (a domain error), subnormals, infinities and NaNs are log's.
#include <math.h>
#include "FloatMath.h"
using rts6x::FloatMath;
extern "C" float logf(float x)
{
    unsigned u = FloatMath::bits(x);
    if (!FloatMath::positiveNormal(u)) return (float)log(x);
    int e;
    double m = FloatMath::logarithm(u, e);
    return (float)(e * 6.9314718055994531e-01 + m);
}

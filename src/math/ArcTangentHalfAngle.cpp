// Spec: ISO C 7.12.4.1 acos, 7.12.4.2 asin - asin(sqrt z) as s, sqrt(z) within a few ulps, and the rest:
// what s^2 lacks of z, exactly (s cut at 26 bits by Veltkamp's 2^27 + 1), over 2 s, and the series.

#include "ArcTangent.h"
#include "SquareRoot.h"
#include <math.h>

namespace rts6x {

double ArcTangent::halfAngle(double z, double &lo)
{
#if defined(__TMS320C6X__)
    double r = SquareRoot::inverse(z), s = z * r;
#else
    double s = sqrt(z), r = 1.0 / s;
#endif
    double h = s * 134217729.0;
    h = h - (h - s);
    double l = s - h;
    lo = ((z - h * h) - (s + h) * l) * (0.5 * r) + s * z * arcSeries(z);
    return s;
}

}  // namespace rts6x

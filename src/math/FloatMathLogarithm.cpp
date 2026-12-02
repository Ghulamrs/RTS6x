// Spec: ln m for a float's logarithms (FloatMath.h) by Logarithm's table (P. Tang's method): x = 2^e m read from the
// bits, m in [1, 2), j = m's fraction rounded to 1/128 (at 128, m halved against r_0 = 1 and e raised), and
// m r_j = 1 + u with r_j = 1/(1 + j/128) to 8 bits, so u is exact (24 bits times 8) and |u| < 2^-7.4; ln m =
// -ln r_j from the table + ln(1 + u) by its Taylor series to u^5, whose next term is below 2^-39 of it.

#include "FloatMath.h"
#include "Logarithm.h"

namespace rts6x {

double FloatMath::logarithm(unsigned u, int &e)
{
    unsigned fraction = u & 0x007FFFFFu;
    e = (int)(u >> 23) - 127;
    int j = (int)(fraction >> 16) + (int)(fraction >> 15 & 1);
    double m = fromBits(0x3F800000u | fraction);
    if (j == 128) {
        m = 0.5 * m;
        e++;
        j = 0;
    }
    double v = m * Logarithm::reciprocal_[j] - 1.0;
    double z = v * v;
    return Logarithm::logHi_[j] + (v + (Logarithm::logLo_[j] - z * (0.5 - v * (3.3333333333333333e-01 +
           v * (-0.25 + v * 0.2)))));
}

}  // namespace rts6x

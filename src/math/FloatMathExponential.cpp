// Spec: 2^(n/128) e^a for a float's exponentials (FloatMath.h), by ExpKernel's table (Cody and Waite's reduction
// with 2^(j/128), as exp has it): n = 128 k + j, 2^(j/128) = top + rest from the table, e^a = 1 + a + a^2/2 + a^3/6
// for |a| <= ln2/256 + 2^-30 (the next term below 2^-38), and 2^k put in the exponent.

#include "FloatMath.h"
#include "ExpKernel.h"
#include "MathBits.h"

namespace rts6x {

double FloatMath::power(int n, double a)
{
    int j = n & 127;
    double t = ExpKernel::powerTop_[j] + ExpKernel::powerRest_[j];
    double p = t + t * (a + a * a * (0.5 + a * 1.6666666666666667e-01));
    return MathBits::scaled(p, n >> 7);
}

}  // namespace rts6x

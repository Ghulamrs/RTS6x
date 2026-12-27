// Spec: ISO C 7.12.4.1 acos, 7.12.4.2 asin - (asin a - a)/a^3 on z = a^2 in [0, 1/4]: its power series
// (the coefficients (2k)!/(4^k k!^2 (2k + 1))) brought to degree 13 through its values at the 14
// Chebyshev points, computed to 80 digits; within 2^-58 of asin a, relative. The even and the odd
// powers in two chains.

#include "ArcTangent.h"

namespace rts6x {

double ArcTangent::arcSeries(double z)
{
    double y = z * z;
    double even = 0.16666666666666666 + y * (0.044642857142551895 + y * (0.02237215744350722 + y *
        (0.01396378001220357 + y * (0.009621842970100282 + y * (0.0030448799094556773 + y *
        -0.01924167174674304)))));
    double odd = 0.07500000000000118 + y * (0.03038194447553234 + y * (0.017352816540325496 + y *
        (0.011566459612121669 + y * (0.009319560794767446 + y * (0.019554513336123378 + y *
        0.02961201126495512)))));
    return even + z * odd;
}

}  // namespace rts6x

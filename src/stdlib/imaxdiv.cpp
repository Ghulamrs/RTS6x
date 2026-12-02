// Spec: ISO C99 7.8.2.2 - imaxdiv: the quotient and the remainder of two intmax_t in one call.

#include <inttypes.h>

extern "C" imaxdiv_t imaxdiv(intmax_t numerator, intmax_t denominator)
{
    imaxdiv_t r;
    r.quot = numerator / denominator;
    r.rem = numerator % denominator;
    return r;
}

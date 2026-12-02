// Spec: ISO C99 7.8.2.1 - imaxabs: intmax_t is long long here, so llabs's answer.

#include <inttypes.h>

extern "C" intmax_t imaxabs(intmax_t n)
{
    return n < 0 ? -n : n;
}

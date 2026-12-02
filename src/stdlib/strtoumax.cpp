// Spec: ISO C99 7.8.2.3 - strtoumax: uintmax_t is unsigned long long here, so strtoull's answer.

#include <inttypes.h>
#include <stdlib.h>

extern "C" uintmax_t strtoumax(const char *text, char **end, int base)
{
    return strtoull(text, end, base);
}

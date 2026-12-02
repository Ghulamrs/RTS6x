// Spec: ISO C99 7.8.2.3 - strtoimax: intmax_t is long long here, so strtoll's answer, its ERANGE and its end pointer.

#include <inttypes.h>
#include <stdlib.h>

extern "C" intmax_t strtoimax(const char *text, char **end, int base)
{
    return strtoll(text, end, base);
}

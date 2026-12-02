// Spec: ISO C99 7.20.6.1 - llabs.

#include <stdlib.h>

extern "C" long long llabs(long long n)
{
    return n < 0 ? -n : n;
}

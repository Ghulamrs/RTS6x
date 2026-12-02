// Spec: ISO C99 7.12.11.4 - nexttoward: nextafter with the direction a long double. On the C6747 a long double is
// a double (eight bytes), so the direction loses nothing and nextafter's answer, and its ERANGE, are nexttoward's.

#include <math.h>

extern "C" double nexttoward(double x, long double y)
{
    return nextafter(x, static_cast<double>(y));
}

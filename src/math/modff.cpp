// Spec: ISO C99 7.12.6.12 modff - x split into a whole part, stored, and a fraction, returned, each with x's sign:
// modf's of the float as a double, both parts exact as floats.
#include <math.h>
extern "C" float modff(float x, float *whole)
{
    double w;
    double f = modf(x, &w);
    *whole = (float)w;
    return (float)f;
}

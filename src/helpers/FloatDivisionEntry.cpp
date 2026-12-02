// Spec: IEEE 754 7.2-7.3 - the general entries of binary64 and binary32 division, by the bits: the
// paths divd.s and divf.s hand over to when an operand or the result is not a normal number.

#include "SoftFloat.h"

namespace rts6x {

namespace {

// The C674x's arithmetic has no subnormals (SPRUFE8 2.8.8, 4.3): it reads a subnormal operand as a zero and writes
// a subnormal result as one, each of its own sign, and sim6747 and vm6747 do the same. Division is this library's,
// in software, and until 1.8 it gave the IEEE answer: DBL_MIN / 2 held the bits of 1.1e-308, which printf showed
// while every comparison and fpclassify saw a zero, and DBL_MIN * 0.5 was a true zero (the electrical engineer's
// trial of cpp11 1.83; TI's rts6740 gives the zero).
unsigned long long flushed(const FloatFormat &format, unsigned long long bits)
{
    const unsigned long long magnitude = bits & ~format.signBit();
    if (magnitude != 0 && (magnitude >> format.fractionBits()) == 0) return format.zero((bits & format.signBit()) != 0);
    return bits;
}

}  // namespace

double FloatArithmetic::divideBinary64(double x, double y)
{
    const FloatFormat f = FloatFormat::binary64();
    return FloatBits::toDouble(flushed(f, divide(f, flushed(f, FloatBits::of(x)), flushed(f, FloatBits::of(y)))));
}

float FloatArithmetic::divideBinary32(float x, float y)
{
    const FloatFormat f = FloatFormat::binary32();
    unsigned long long q = flushed(f, divide(f, flushed(f, FloatBits::of(x)), flushed(f, FloatBits::of(y))));
    return FloatBits::toFloat(q);
}

}  // namespace rts6x

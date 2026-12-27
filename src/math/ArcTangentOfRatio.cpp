// Spec: ISO C 7.12.4.3 atan, 7.12.4.4 atan2 - with n <= d and c = j/32 within 1/64 of n/d,
// atan(n/d) = atan c + atan t, t = (n - c d)/(d + c n) (the addition formula with the quotient
// formed once); t by a near reciprocal corrected by the exact remainder.

#include "ArcTangent.h"
#include "MathBits.h"
#include "NewtonIteration.h"

namespace rts6x {

double ArcTangent::ofRatio(double n, double d, double kh, double kl, int subtract)
{
    union { double d; unsigned w[2]; } v;
    // j = nearest(32 n/d) from d's seed reciprocal (within 2^-8): j in 0..32.
    v.d = d;
    v.d = n * NewtonIteration::seed_[v.w[1] >> 13 & 127] * 32.0 + 6755399441055744.0;
    int j = (int)v.w[0];
    double c = (double)j * 0.03125;
    // n - c d and d + c n as double-doubles: d and n cut at 47 bits, so c times each part is exact.
    double h = MathBits::cut(d, 0xFFFFFFC0u);
    double s = n - c * h, b = s - n;
    double nl = ((n - (s - b)) - (c * h + b)) - c * (d - h);
    h = MathBits::cut(n, 0xFFFFFFC0u);
    double dh = d + c * h;
    double dl = (c * h - (dh - d)) + c * (n - h);
    // 1/dh within 2^-32, so th + tl = t(1 - e^2).
    double r = NewtonIteration::approximate(dh);
    double th = s * r;
    // s - th dh exactly: th and dh split by Veltkamp's 2^27 + 1 (Dekker's product).
    double p = th * 134217729.0, q = dh * 134217729.0;
    p = p - (p - th);
    q = q - (q - dh);
    b = th * dh;
    double tl = ((((s - b) - (((p * q - b) + p * (dh - q) + (th - p) * q) + (th - p) * (dh - q))) + nl)
                 - th * dl) * r;
    // atan t - t to t^13 (|t| < 0.02: truncation below 2^-80 relative), tl (< 2^-32 t) times
    // atan's slope 1/(1 + t^2) to t^4; then atan c + atan t.
    b = th * th;
    s = atan32Hi_[j] + th;
    double lo = (th - (s - atan32Hi_[j])) + (atan32Lo_[j]
                + (tl - tl * b * (1.0 - b) + th * b * (-0.3333333333333333 + b * (0.2 + b * (-0.14285714285714285
                   + b * (0.1111111111111111 + b * (-0.09090909090909091 + b * 0.07692307692307693)))))));
    if (subtract) { s = -s; lo = -lo; }
    // The constant's head plus +-s exactly (fast two-sum; a constant of zero leaves s as it is).
    b = kh + s;
    return b + ((s - (b - kh)) + (kl + lo));
}

}  // namespace rts6x

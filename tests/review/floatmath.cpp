// RTS6x 1.9's float functions (src\math\FloatMath.h) against the double ones: each is called at SWEEP arguments
// spread over its range - uniform in the exponent, both signs where they mean something - and its result compared
// with the double function's at the same argument, in units in the last place of the float. A function passes when
// no result is off by an ulp or more; those that are exact (floorf, truncf, fmodf, ...) must equal the double one
// rounded. Then the special values and errno the C library promises, and fmaf where a double's sum lies halfway.
// SWEEP is 300 by default (c6747.ps1's run under sim6747; 3,000 passed there too); -DSWEEP=1000000 -DREPORT on
// Windows against grt prints each function's largest error and how often it is not the float nearest the double -
// all 36 within 0.501 ulp, and sqrtf and the exact ones always the nearest, at RTS6x 1.9.
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef SWEEP
#define SWEEP 300
#endif

static unsigned bitsOf(float f) { unsigned u; memcpy(&u, &f, sizeof u); return u; }
static float fromBits(unsigned u) { float f; memcpy(&f, &u, sizeof f); return f; }

static unsigned seed = 12345u;
static unsigned next() { seed = seed * 1664525u + 1013904223u; return seed; }
// A float with its exponent uniform in [lo, hi] and a random fraction; negative too when signed.
static float spread(int lo, int hi, bool both)
{
    unsigned e = (unsigned)(lo + (int)(next() % (unsigned)(hi - lo + 1)) + 127);
    unsigned u = e << 23 | (next() >> 9);
    if (both && (next() & 0x100u)) u |= 0x80000000u;
    return fromBits(u);
}
// Uniform in [a, b].
static float within(double a, double b) { return (float)(a + (b - a) * (next() >> 8) / 16777216.0); }

// The ulp of a float at |r|: 2^(e - 23) for r in [2^e, 2^(e+1)), the least subnormal's spacing below FLT_MIN.
static double ulpAt(double r)
{
    r = fabs(r);
    if (r < FLT_MIN) return ldexp(1.0, -149);
    int e;
    frexp(r, &e);
    return ldexp(1.0, e - 24);
}

struct Tally {
    const char *name;
    double worst;
    float at, at2;
    long count, notNearest, bad;
};
static void note(Tally &t, float x, float x2, float got, double want, bool exact)
{
    t.count++;
    float nearest = (float)want;
    if (got != got || want != want) {
        if ((got != got) != (want != want)) { t.bad++; t.at = x; t.at2 = x2; }
        return;
    }
    if (bitsOf(got) != bitsOf(nearest)) {
        t.notNearest++;
        if (exact) { t.bad++; t.at = x; t.at2 = x2; }
    }
    if (fabs(nearest) > FLT_MAX || fabs((double)got) > FLT_MAX) {
        if (bitsOf(got) != bitsOf(nearest)) { t.bad++; t.at = x; t.at2 = x2; }
        return;
    }
    double e = fabs((double)got - want) / ulpAt(want);
    if (e > t.worst) { t.worst = e; t.at = x; t.at2 = x2; }
    if (e >= 1.0) t.bad++;
}
static int failures = 0;
static void report(const Tally &t)
{
#ifdef REPORT
    printf("%-11s %8ld  worst %.3f ulp at %.9g %.9g  not nearest %ld  bad %ld\n", t.name, t.count, t.worst,
           (double)t.at, (double)t.at2, t.notNearest, t.bad);
#else
    if (t.bad) printf("%-11s %ld of %ld off by an ulp or more, as at %.9g %.9g\n", t.name, t.bad, t.count, (double)t.at, (double)t.at2);
    else printf("%-11s within an ulp\n", t.name);
#endif
    if (t.bad) failures++;
}

typedef float (*F1)(float);
typedef double (*D1)(double);
static void unary(const char *name, F1 f, D1 d, int lo, int hi, bool both, bool exact)
{
    Tally t = { name, 0, 0, 0, 0, 0, 0 };
    for (long i = 0; i < SWEEP; i++) {
        float x = spread(lo, hi, both);
        note(t, x, 0, f(x), d(x), exact);
    }
    report(t);
}
static void interval(const char *name, F1 f, D1 d, double a, double b, bool exact)
{
    Tally t = { name, 0, 0, 0, 0, 0, 0 };
    for (long i = 0; i < SWEEP; i++) {
        float x = within(a, b);
        note(t, x, 0, f(x), d(x), exact);
    }
    report(t);
}

// The double ones as plain functions, whatever a header makes of their names.
static double dsqrt(double x) { return sqrt(x); }
static double dsin(double x) { return sin(x); }
static double dcos(double x) { return cos(x); }
static double dtan(double x) { return tan(x); }
static double dexp(double x) { return exp(x); }
static double dexp2(double x) { return exp2(x); }
static double dlog(double x) { return log(x); }
static double dlog2(double x) { return log2(x); }
static double dlog10(double x) { return log10(x); }
static double datan(double x) { return atan(x); }
static double dasin(double x) { return asin(x); }
static double dacos(double x) { return acos(x); }
static double dsinh(double x) { return sinh(x); }
static double dcosh(double x) { return cosh(x); }
static double dtanh(double x) { return tanh(x); }
static double dcbrt(double x) { return cbrt(x); }
static double dexpm1(double x) { return expm1(x); }
static double dlog1p(double x) { return log1p(x); }
static double derf(double x) { return erf(x); }
static double derfc(double x) { return erfc(x); }
static double dtgamma(double x) { return tgamma(x); }
static double dfloor(double x) { return floor(x); }
static double dceil(double x) { return ceil(x); }
static double dtrunc(double x) { return trunc(x); }
static double dround(double x) { return round(x); }
static double drint(double x) { return rint(x); }
static double dfabs(double x) { return fabs(x); }
static float sqrtF(float x) { return sqrtf(x); }
static float sinF(float x) { return sinf(x); }
static float cosF(float x) { return cosf(x); }
static float tanF(float x) { return tanf(x); }
static float expF(float x) { return expf(x); }
static float exp2F(float x) { return exp2f(x); }
static float logF(float x) { return logf(x); }
static float log2F(float x) { return log2f(x); }
static float log10F(float x) { return log10f(x); }
static float atanF(float x) { return atanf(x); }
static float asinF(float x) { return asinf(x); }
static float acosF(float x) { return acosf(x); }
static float sinhF(float x) { return sinhf(x); }
static float coshF(float x) { return coshf(x); }
static float tanhF(float x) { return tanhf(x); }
static float cbrtF(float x) { return cbrtf(x); }
static float expm1F(float x) { return expm1f(x); }
static float log1pF(float x) { return log1pf(x); }
static float erfF(float x) { return erff(x); }
static float erfcF(float x) { return erfcf(x); }
static float tgammaF(float x) { return tgammaf(x); }
static float floorF(float x) { return floorf(x); }
static float ceilF(float x) { return ceilf(x); }
static float truncF(float x) { return truncf(x); }
static float roundF(float x) { return roundf(x); }
static float rintF(float x) { return rintf(x); }
static float fabsF(float x) { return fabsf(x); }

static void special(const char *what, float got, float want, int err, int wantErr)
{
    bool same = (got != got && want != want) || bitsOf(got) == bitsOf(want);
    if (!same || err != wantErr) {
        printf("%-30s %.9g errno %d, not %.9g errno %d\n", what, (double)got, err, (double)want, wantErr);
        failures++;
    }
}
#define SPECIAL(call, want, wantErr) do { errno = 0; float g_ = call; special(#call, g_, want, errno, wantErr); } while (0)

int main()
{
    unary("sqrtf", sqrtF, dsqrt, -126, 127, false, true);
    interval("sinf", sinF, dsin, -10.0, 10.0, false);
    unary("sinf", sinF, dsin, -12, 27, true, false);
    interval("cosf", cosF, dcos, -10.0, 10.0, false);
    unary("cosf", cosF, dcos, -12, 27, true, false);
    interval("tanf", tanF, dtan, -10.0, 10.0, false);
    unary("tanf", tanF, dtan, -12, 27, true, false);
    interval("expf", expF, dexp, -87.0, 88.7, false);
    interval("exp2f", exp2F, dexp2, -126.0, 127.9, false);
    unary("logf", logF, dlog, -126, 127, false, false);
    interval("logf", logF, dlog, 0.5, 2.0, false);
    unary("log2f", log2F, dlog2, -126, 127, false, false);
    interval("log2f", log2F, dlog2, 0.5, 2.0, false);
    unary("log10f", log10F, dlog10, -126, 127, false, false);
    unary("atanf", atanF, datan, -20, 30, true, false);
    interval("asinf", asinF, dasin, -1.0, 1.0, false);
    interval("acosf", acosF, dacos, -1.0, 1.0, false);
    interval("sinhf", sinhF, dsinh, -89.0, 89.0, false);
    interval("coshf", coshF, dcosh, -89.0, 89.0, false);
    interval("tanhf", tanhF, dtanh, -10.0, 10.0, false);
    unary("cbrtf", cbrtF, dcbrt, -126, 127, true, false);
    interval("expm1f", expm1F, dexpm1, -20.0, 88.0, false);
    unary("log1pf", log1pF, dlog1p, -20, 120, false, false);
    interval("erff", erfF, derf, -5.0, 5.0, false);
    interval("erfcf", erfcF, derfc, -5.0, 9.0, false);
    interval("tgammaf", tgammaF, dtgamma, 0.01, 34.0, false);
    unary("floorf", floorF, dfloor, -10, 30, true, true);
    unary("ceilf", ceilF, dceil, -10, 30, true, true);
    unary("truncf", truncF, dtrunc, -10, 30, true, true);
    unary("roundf", roundF, dround, -10, 30, true, true);
    unary("rintf", rintF, drint, -10, 30, true, true);
    unary("fabsf", fabsF, dfabs, -126, 127, true, true);
    {
        Tally t = { "atan2f", 0, 0, 0, 0, 0, 0 };
        for (long i = 0; i < SWEEP; i++) {
            float y = spread(-30, 30, true), x = spread(-30, 30, true);
            note(t, y, x, atan2f(y, x), atan2((double)y, (double)x), false);
        }
        report(t);
    }
    {
        Tally t = { "powf", 0, 0, 0, 0, 0, 0 };
        for (long i = 0; i < SWEEP; i++) {
            float x = spread(-20, 20, false);
            double lx = fabs(log((double)x));
            float y = within(-80.0 / lx, 80.0 / lx);
            note(t, x, y, powf(x, y), pow((double)x, (double)y), false);
        }
        report(t);
    }
    {
        Tally t = { "hypotf", 0, 0, 0, 0, 0, 0 };
        for (long i = 0; i < SWEEP; i++) {
            float x = spread(-60, 60, true), y = spread(-60, 60, true);
            note(t, x, y, hypotf(x, y), hypot((double)x, (double)y), false);
        }
        report(t);
    }
    {
        Tally t = { "fmodf", 0, 0, 0, 0, 0, 0 };
        for (long i = 0; i < SWEEP; i++) {
            float x = spread(-20, 40, true), y = spread(-20, 20, true);
            note(t, x, y, fmodf(x, y), fmod((double)x, (double)y), true);
        }
        report(t);
    }

    // the special values and errno
    SPECIAL(sqrtf(-1.0f) == sqrtf(-1.0f) ? 0.0f : 1.0f, 1.0f, EDOM);
    SPECIAL(sqrtf(-0.0f), -0.0f, 0);
    SPECIAL(sqrtf(HUGE_VALF), HUGE_VALF, 0);
    SPECIAL(expf(100.0f), HUGE_VALF, ERANGE);
    SPECIAL(expf(-200.0f), 0.0f, ERANGE);
    SPECIAL(expf(-HUGE_VALF), 0.0f, 0);
    SPECIAL(expf(0.0f), 1.0f, 0);
    SPECIAL(exp2f(10.0f), 1024.0f, 0);
    SPECIAL(exp2f(-3.0f), 0.125f, 0);
    SPECIAL(logf(0.0f), -HUGE_VALF, ERANGE);
    SPECIAL(logf(1.0f), 0.0f, 0);
    SPECIAL(logf(-1.0f) == logf(-1.0f) ? 0.0f : 1.0f, 1.0f, EDOM);
    SPECIAL(log2f(1024.0f), 10.0f, 0);
    SPECIAL(log2f(0.125f), -3.0f, 0);
    SPECIAL(log10f(1000.0f), 3.0f, 0);
    SPECIAL(log10f(0.001f), -3.0f, 0);
    SPECIAL(powf(2.0f, 10.0f), 1024.0f, 0);
    SPECIAL(powf(10.0f, 50.0f), HUGE_VALF, ERANGE);
    SPECIAL(powf(10.0f, -50.0f), 0.0f, ERANGE);
    SPECIAL(powf(-2.0f, 3.0f), -8.0f, 0);
    SPECIAL(powf(0.0f, -1.0f), HUGE_VALF, ERANGE);
    SPECIAL(powf(1.0f, 1e30f), 1.0f, 0);
    SPECIAL(sinf(-0.0f), -0.0f, 0);
    SPECIAL(cosf(-0.0f), 1.0f, 0);
    SPECIAL(tanf(-0.0f), -0.0f, 0);
    SPECIAL(sinf(HUGE_VALF) == sinf(HUGE_VALF) ? 0.0f : 1.0f, 1.0f, EDOM);
    SPECIAL(atanf(HUGE_VALF), 1.57079637f, 0);
    SPECIAL(atan2f(0.0f, -1.0f), 3.14159274f, 0);
    SPECIAL(atan2f(-1.0f, 0.0f), -1.57079637f, 0);
    SPECIAL(floorf(-0.5f), -1.0f, 0);
    SPECIAL(ceilf(-0.5f), -0.0f, 0);
    SPECIAL(roundf(-2.5f), -3.0f, 0);
    SPECIAL(roundf(0.49999997f), 0.0f, 0);
    SPECIAL(truncf(-0.75f), -0.0f, 0);
    SPECIAL(rintf(2.5f), 2.0f, 0);
    SPECIAL(copysignf(3.0f, -0.0f), -3.0f, 0);
    SPECIAL(nextafterf(1.0f, 2.0f), 1.00000012f, 0);
    SPECIAL(nextafterf(FLT_MAX, HUGE_VALF), HUGE_VALF, ERANGE);
    SPECIAL(nexttowardf(1.0f, 0.0), 0.99999994f, 0);
    SPECIAL(fmaxf(1.0f, NAN), 1.0f, 0);
    SPECIAL(fdimf(3.0f, 5.0f), 0.0f, 0);
    SPECIAL(ldexpf(1.0f, 200), HUGE_VALF, ERANGE);
    SPECIAL((float)ilogbf(8.0f), 3.0f, 0);
    SPECIAL(logbf(0.25f), -2.0f, 0);
    {
        int e;
        float m = frexpf(48.0f, &e);
        SPECIAL(m * 100.0f + (float)e, 81.0f, 0);
        float whole;
        float f = modff(-3.25f, &whole);
        SPECIAL(f * 100.0f + whole, -28.0f, 0);
        int q;
        float r = remquof(7.0f, 2.0f, &q);
        SPECIAL(r * 10.0f + (float)(q & 7), -6.0f, 0);
    }
    // fmaf: x y = 1 + 2^-11 + 2^-24, halfway between two floats; z of 2^-80 decides it
    float a = 1.00024414f;  // 1 + 2^-12
    SPECIAL(fmaf(a, a, 8.27180613e-25f), 1.00048840f, 0);
    SPECIAL(fmaf(a, a, -8.27180613e-25f), 1.00048828f, 0);
    SPECIAL(fmaf(2.0f, 3.0f, 1.0f), 7.0f, 0);

    printf("%s\n", failures ? "float functions: FAILED" : "float functions: all within an ulp");
    return failures != 0;
}

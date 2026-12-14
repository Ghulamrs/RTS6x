// Spec: TI's C6000 compiler (SPRUI04, "Using Intrinsics to Access Assembly Language Statements"), _disable_interrupts,
// _enable_interrupts and _restore_interrupts - intrinsics there, compiled in place; functions here, which GRIDE's c90
// and cpp11 call as any other (the user, 2026-12-14: "Does the cpp11/TMS6747 support _enable_interrupts() etc", then
// "ok, go ahead"). <c6x.h> declares them.
//
// GIE, bit 0 of CSR, is the C6000's global interrupt enable. Each returns CSR as it was, so that
//     unsigned int old = _disable_interrupts();  ...  _restore_interrupts(old);
// puts the enable back as it was found, whether it was on or off - the pattern TI's code and its BIOS use. An interrupt
// taken between the read of CSR and its write saves and restores CSR (PGIE back to GIE on B IRP), so the write puts
// back what the routine left: nothing it changed is lost.

#include <c6x.h>

extern "C" unsigned int _disable_interrupts(void)
{
    const unsigned int old = CSR;
    CSR = old & ~1u;
    return old;
}

extern "C" unsigned int _enable_interrupts(void)
{
    const unsigned int old = CSR;
    CSR = old | 1u;
    return old;
}

extern "C" void _restore_interrupts(unsigned int csr)
{
    CSR = csr;
}

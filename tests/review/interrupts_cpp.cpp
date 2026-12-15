/* interrupts_cpp.cpp - the same in C++: RTS6x 1.10's _disable_interrupts, _enable_interrupts and _restore_interrupts (c6x.h), the review of
   2026-12-14: GIE, bit 0 of CSR, off and on, and each call's CSR as it was */
#include <stdio.h>
#include <c6x.h>

int main(void)
{
    unsigned int was, old;
    _enable_interrupts();
    was = CSR & 1u;
    old = _disable_interrupts();
    printf("on %u, off %u, the old had GIE %u\n", was, CSR & 1u, old & 1u);
    _restore_interrupts(old);
    printf("restored %u\n", CSR & 1u);
    old = _disable_interrupts();
    printf("off again %u\n", CSR & 1u);
    old = _disable_interrupts();     /* off, and off again: the old says off */
    _restore_interrupts(old);
    printf("still off %u\n", CSR & 1u);
    printf("enable gives the old %u\n", _enable_interrupts() & 1u);
    printf("now on %u\n", CSR & 1u);
    return 0;
}

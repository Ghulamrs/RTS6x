// Spec: ISO C++11 15.5.2/3 - what an unexpected handler throws outside the exception specification becomes a
// std::bad_exception where the specification allows one. The class is <exception>'s, so the object thrown is
// the one a program's handler names; thrown from here for __cxa_call_unexpected, which keeps to RTS6x's own
// declarations of the handlers.

#include <exception>

extern "C" void __rts6x_bad_exception(void)
{
    throw std::bad_exception();
}

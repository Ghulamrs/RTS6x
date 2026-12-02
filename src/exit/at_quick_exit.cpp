// Spec: ISO C11 7.22.4.3, ISO C++11 18.5/10 - at_quick_exit registers a function for quick_exit; zero if it was.

#include "QuickExit.h"

extern "C" int at_quick_exit(void (*function)(void))
{
    return rts6x::QuickExit::add(function);
}

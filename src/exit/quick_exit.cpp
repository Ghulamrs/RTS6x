// Spec: ISO C11 7.22.4.7, ISO C++11 18.5/13 - quick_exit: the functions at_quick_exit registered, last first, then
// the program ended as _Exit ends it - no atexit function called, no stream written.

#include "QuickExit.h"

extern "C" void quick_exit(int status)
{
    rts6x::QuickExit::run(status);
}

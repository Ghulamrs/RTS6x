// Spec: ISO C++11 15.5.2 with the Itanium C++ ABI EH 2.5.3 and the ARM EHABI 8.4 - __cxa_call_unexpected:
// an exception left a function whose exception specification does not allow it. The exception is handled, and
// std::unexpected()'s handler called - whose default is terminate. What that handler throws is measured against
// the same specification: allowed, it goes on from the call of the function; not allowed, it is replaced by
// std::bad_exception where the specification allows that; and otherwise the program is terminated.
//
// The unwinder enters this as if the function's caller had called it (ExceptionThrow.cpp), so "goes on from the
// call of the function" is an ordinary throw out of here. Until 1.5 the handler was called from inside the
// unwinder and only for a specification that allowed nothing.

#include "Exception.h"
#include "Handlers.h"

extern "C" void *__cxa_begin_catch(void *exception);
extern "C" void __cxa_end_catch(void);
extern "C" void __rts6x_bad_exception(void);

namespace {

// The first exception's handling ends when this function is left, whichever way.
struct Handled {
    ~Handled();
};

Handled::~Handled()
{
    __cxa_end_catch();
}

// Whether the specification takes the exception now being handled - the one a handler here has just caught.
bool allows(const unsigned *list, unsigned count)
{
    rts6x::Exception *thrown = rts6x::Exception::caught();
    if (!thrown) return false;
    for (unsigned i = 0; i < count; i++)
        if (thrown->matches(list[i])) return true;
    return false;
}

}  // namespace

extern "C" void __cxa_call_unexpected(void *exception)
{
    rts6x::Exception *first = static_cast<rts6x::Exception *>(exception);
    const unsigned *list = first->specList;
    const unsigned count = first->specCount;
    __cxa_begin_catch(exception);
    Handled handled;
    try {
        rts6x::Handlers::unexpected();      // the handler, then terminate should it return
    } catch (...) {
        if (allows(list, count)) throw;
        try {
            __rts6x_bad_exception();
        } catch (...) {
            if (allows(list, count)) throw;
        }
        rts6x::Handlers::terminate();
    }
}

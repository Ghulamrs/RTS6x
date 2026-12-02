// Spec: ISO C++11 18.8.5 [propagation] with the Itanium C++ ABI's dependent exceptions - what exception_ptr asks
// of the runtime: the exception being handled, held once more; a hold taken and let go; and an exception thrown
// again from its pointer. The class and the three functions the program sees are cxx\exception_ptr.cpp's, over
// <exception>; these are the same in C's terms, so that file needs nothing of the unwinder's.

#include <stdlib.h>
#include <string.h>
#include "Exception.h"
#include "Handlers.h"
#include "UnwindContext.h"

// The object of the exception being handled, with one more holding it; null when none is handled.
extern "C" void *__rts6x_exception_current(void)
{
    rts6x::Exception *e = rts6x::Exception::caught();
    if (!e) return 0;
    if (e->primary) e = e->primary;
    e->references++;
    return e->object();
}

extern "C" void __rts6x_exception_hold(void *object)
{
    if (object) rts6x::Exception::of(object)->references++;
}

extern "C" void __rts6x_exception_release(void *object)
{
    if (object) rts6x::Exception::release(rts6x::Exception::of(object));
}

// rethrow_exception: a dependent exception for the object, thrown from the context context.s stored. The object
// may be in flight or handled already - the dependent has a place of its own among the exceptions caught.
extern "C" void __rts6x_throw_dependent(void *object, rts6x::UnwindContext *context)
{
    if (!object) rts6x::Handlers::terminate();
    rts6x::Exception *primary = rts6x::Exception::of(object);
    rts6x::Exception *e = static_cast<rts6x::Exception *>(malloc(sizeof(rts6x::Exception)));
    if (!e) rts6x::Handlers::terminate();
    memset(e, 0, sizeof(rts6x::Exception));
    e->primary = primary;
    primary->references++;
    e->type = primary->type;
    rts6x::Exception::uncaught_++;
    e->raise(*context);
}

// Spec: Itanium C++ ABI EH 2.2-2.5 (S3) - the header the runtime keeps in front of each thrown
// object: its type and destructor, the handlers that hold it, whether it was rethrown, the chain of
// exceptions caught and not finished; and what the two phases of a throw decide about it.
#ifndef RTS6X_EXCEPTION_H
#define RTS6X_EXCEPTION_H

namespace rts6x {

class UnwindContext;

class Exception {
public:
    // The header of the object __cxa_allocate_exception handed out, and back.
    static Exception *of(void *object) { return static_cast<Exception *>(object) - 1; }
    // A dependent exception's object is its primary's (below).
    void *object() { return primary ? static_cast<void *>(primary + 1) : static_cast<void *>(this + 1); }

    // ExceptionThrow.cpp: what __cxa_throw and __cxa_rethrow do, and a cleanup's end.
    void raise(UnwindContext &context);
    static void resume(UnwindContext &context);

    // ExceptionCatch.cpp: the handlers.
    void *begin();
    static void end();
    // One holder of the object less (references, below); with the last, the object is destroyed and freed.
    static void release(Exception *e);
    static Exception *caught() { return caught_; }
    // Whether a handler of catchType takes this exception, and what it then receives (ExceptionMatch.cpp).
    bool matches(unsigned catchType);
    static int uncaught() { return uncaught_; }

    const void *type;
    void (*destroy)(void *);
    // Phase one's answer: the frame and descriptor of the handler, and what it receives.
    unsigned barrierFrame, barrierDescriptor;
    void *adjusted;
    void *pointer;
    // The frame of the cleanup being run, which __cxa_end_cleanup goes on from.
    unsigned cleanupFrame;
    Exception *nextCleanup;
    Exception *nextCaught;
    int handlers;
    bool rethrown;
    // The exception specification this exception broke - its types and how many - for __cxa_call_unexpected,
    // which measures what the unexpected handler throws against the same list ([except.unexpected]/2).
    unsigned specCount;
    const unsigned *specList;
    // **Who holds the object** (1.6, for exception_ptr - ISO C++11 18.8.5): the throw, while the exception is in
    // flight or being handled, and each exception_ptr that refers to it; the object lives until the last lets go.
    int references;
    // **A dependent exception** is what rethrow_exception throws: a header of its own for an object another
    // header - the primary - owns, so that one object may be in flight or handled more than once at a time.
    // Null for an exception a throw-expression made. A dependent holds its primary once.
    Exception *primary;
    // Padding to 64 bytes, so the object after the header is 8-aligned as malloc's own block.
    int reserved_;

    // The exceptions caught and not finished, the latest first; those being unwound, likewise.
    static Exception *caught_;
    static Exception *cleaning_;
    static int uncaught_;
    // The exception thrown or rethrown last: the one in flight while uncaught_ is above 0, which the default
    // terminate handler names (Handlers.cpp).
    static Exception *raised_;

private:
    // Phase one: the handler for this exception from (pc, context), or false.
    bool search(unsigned pc, const UnwindContext &context);
    // Phase two from (pc, context).
    void unwind(unsigned pc, UnwindContext &context);
};

static_assert(sizeof(Exception) % 8 == 0, "the header keeps the thrown object 8-aligned");

}  // namespace rts6x

#endif

// RTS6x's exception_ptr (ISO C++11 18.8.5; eh\ExceptionPointer.cpp): what the standard leaves unspecified and
// RTS6x decides - the exception is never copied. current_exception refers to the object the throw made,
// rethrow_exception throws that object, a handler by reference sees what an earlier handler wrote into it, and
// the object is destroyed once: when its handling is over and the last pointer has gone, whichever is later.
#include <cstdio>
#include <exception>

static int made, copied, destroyed;
struct Thing {
    int v;
    Thing(int v) : v(v) { made++; }
    Thing(const Thing &o) : v(o.v) { copied++; }
    ~Thing() { destroyed++; }
};

static void counts(const char *when)
{
    std::printf("%s: made %d copied %d destroyed %d\n", when, made, copied, destroyed);
}

int main()
{
    std::exception_ptr p;
    Thing *first = 0;
    try { throw Thing(1); }
    catch (Thing &t) {
        first = &t;
        p = std::current_exception();
        counts("in the first handler");
    }
    counts("after it, a pointer held");

    // the same object, and what a handler writes stays in it
    try { std::rethrow_exception(p); }
    catch (Thing &t) { std::printf("same object %d\n", (int)(&t == first)); t.v = 2; }
    try { std::rethrow_exception(p); }
    catch (Thing &t) { std::printf("same object %d, v %d\n", (int)(&t == first), t.v); }

    // pointers to one exception are equal however they were come by; to two exceptions, unequal
    try { std::rethrow_exception(p); }
    catch (...) {
        std::exception_ptr q = std::current_exception();
        std::printf("equal %d\n", (int)(p == q));
        try { throw Thing(3); }
        catch (...) { std::printf("another: equal %d\n", (int)(p == std::current_exception())); }
        counts("the other handled");
    }

    // handled twice at once, and the pointer let go inside: the object stands until both handlers are done
    try { std::rethrow_exception(p); }
    catch (Thing &a) {
        try { std::rethrow_exception(p); }
        catch (Thing &b) {
            p = nullptr;
            std::printf("twice %d\n", (int)(&a == &b));
            counts("no pointer, two handlers");
        }
        counts("no pointer, one handler");
    }
    counts("no pointer, no handler");

    // throw; of an exception thrown from its pointer goes on with the same object
    p = std::make_exception_ptr(Thing(4));
    counts("make_exception_ptr");
    try {
        try { std::rethrow_exception(p); }
        catch (Thing &t) { first = &t; throw; }
    } catch (Thing &t) { std::printf("throw; same object %d\n", (int)(&t == first)); }
    p = nullptr;
    counts("at the end");
    return 0;
}

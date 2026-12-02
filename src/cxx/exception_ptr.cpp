// Spec: ISO C++11 18.8.5 [propagation] - exception_ptr, current_exception and rethrow_exception. The class is
// <exception>'s (libstdc++'s shape: one pointer, to the exception object); a pointer holds its object once,
// copies hold it again, and the object lives until the handling is over and the last pointer has gone
// (eh\ExceptionPointer.cpp). rethrow_exception throws the object itself, not a copy of it.

#include <exception>

extern "C" void *__rts6x_exception_current(void);
extern "C" void __rts6x_exception_hold(void *object);
extern "C" void __rts6x_exception_release(void *object);
extern "C" void __rts6x_throw_again(void *object);

namespace std {

namespace __exception_ptr {

exception_ptr::exception_ptr() noexcept : object_(0) {}

exception_ptr::exception_ptr(const exception_ptr &other) noexcept : object_(other.object_)
{
    __rts6x_exception_hold(object_);
}

exception_ptr::~exception_ptr() noexcept
{
    __rts6x_exception_release(object_);
}

exception_ptr &exception_ptr::operator=(const exception_ptr &other) noexcept
{
    // the new one held first, so that a pointer assigned to itself keeps its object
    __rts6x_exception_hold(other.object_);
    __rts6x_exception_release(object_);
    object_ = other.object_;
    return *this;
}

void exception_ptr::swap(exception_ptr &other) noexcept
{
    void *mine = object_;
    object_ = other.object_;
    other.object_ = mine;
}

// two pointers are equal when they refer to the same object, or to none; the class is one pointer
bool operator==(const exception_ptr &a, const exception_ptr &b) noexcept
{
    return *reinterpret_cast<void *const *>(&a) == *reinterpret_cast<void *const *>(&b);
}

}  // namespace __exception_ptr

exception_ptr current_exception() noexcept
{
    exception_ptr p;
    *reinterpret_cast<void **>(&p) = __rts6x_exception_current();
    return p;
}

void rethrow_exception(exception_ptr p)
{
    __rts6x_throw_again(*reinterpret_cast<void **>(&p));
}

}  // namespace std

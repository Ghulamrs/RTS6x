// Spec: ISO C++11 5.2.7/9 - a dynamic_cast to a reference type that fails throws std::bad_cast - and the
// Itanium C++ ABI's __cxa_bad_cast, the routine a compiler calls for it (cpp11 does, as clang). The class is
// <typeinfo>'s, so the object thrown is the one a program's handler names.

#include <typeinfo>

extern "C" void __cxa_bad_cast(void)
{
    throw std::bad_cast();
}

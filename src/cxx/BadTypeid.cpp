// Spec: ISO C++11 5.2.8/2 - typeid of the object a null pointer points at throws std::bad_typeid - and the
// Itanium C++ ABI's __cxa_bad_typeid, the routine a compiler calls where it finds the pointer null (cpp11 does,
// as clang). The class is <typeinfo>'s, so the object thrown is the one a program's handler names.

#include <typeinfo>

extern "C" void __cxa_bad_typeid(void)
{
    throw std::bad_typeid();
}

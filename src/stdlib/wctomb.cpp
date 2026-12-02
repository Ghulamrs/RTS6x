// Spec: ISO C 7.20.7.3 - wctomb in the "C" locale: a wide character a byte can hold is that byte, one character;
// any other has no multibyte character and is -1. With no array, zero: no encoding has a shift state.

#include <stdlib.h>

extern "C" int wctomb(char *s, wchar_t wide)
{
    if (!s) return 0;
    if (static_cast<unsigned>(wide) > 255u) return -1;
    *s = static_cast<char>(wide);
    return 1;
}

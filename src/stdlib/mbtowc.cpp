// Spec: ISO C 7.20.7.2 - mbtowc in the "C" locale, as mblen here: a character is one byte and becomes the wide
// character of its value. With no string, zero: no encoding has a shift state. Zero for the null character, one for
// any other, -1 when there is no byte to look at.

#include <stdlib.h>

extern "C" int mbtowc(wchar_t *wide, const char *s, size_t n)
{
    if (!s) return 0;
    if (n == 0) return -1;
    if (wide) *wide = static_cast<wchar_t>(static_cast<unsigned char>(*s));
    return *s ? 1 : 0;
}

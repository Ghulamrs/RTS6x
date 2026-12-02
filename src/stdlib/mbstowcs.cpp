// Spec: ISO C 7.20.8.1 - mbstowcs in the "C" locale, as mblen here and the Microsoft runtime's: a character is one
// byte and becomes the wide character of its value. At most n wide characters are stored, the null one among them
// when it is reached, and the count answered leaves it out; with no destination, the count alone (C99).

#include <stdlib.h>

extern "C" size_t mbstowcs(wchar_t *to, const char *from, size_t n)
{
    size_t k = 0;
    if (!to) {
        while (from[k]) k++;
        return k;
    }
    for (; k < n; k++) {
        to[k] = static_cast<wchar_t>(static_cast<unsigned char>(from[k]));
        if (!from[k]) break;
    }
    return k;
}

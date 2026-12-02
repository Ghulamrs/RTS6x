// Spec: ISO C 7.20.8.2 - wcstombs in the "C" locale, as wctomb here: each wide character a byte can hold is that
// byte; one that a byte cannot hold stops the conversion with (size_t)-1. At most n bytes are stored, the null one
// among them when it is reached, and the count answered leaves it out; with no destination, the count alone (C99).

#include <stdlib.h>

extern "C" size_t wcstombs(char *to, const wchar_t *from, size_t n)
{
    size_t k = 0;
    for (;; k++) {
        if (to && k == n) break;
        if (static_cast<unsigned>(from[k]) > 255u) return static_cast<size_t>(-1);
        if (to) to[k] = static_cast<char>(from[k]);
        if (!from[k]) break;
    }
    return k;
}

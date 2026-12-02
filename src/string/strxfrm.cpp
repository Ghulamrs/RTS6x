// Spec: ISO C 7.21.4.5 - strxfrm in the "C" locale, where strcoll is strcmp: the transformed string is the string
// itself. At most n characters are stored, the null character among them; the length of the whole is answered,
// and with n zero nothing is stored and the array may be null.

#include <string.h>

extern "C" size_t strxfrm(char *to, const char *from, size_t n)
{
    size_t length = strlen(from);
    if (n > 0) {
        size_t copied = length < n ? length : n - 1;
        for (size_t i = 0; i < copied; i++) to[i] = from[i];
        if (length < n) to[length] = '\0';
    }
    return length;
}

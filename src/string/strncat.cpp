// Spec: ISO C 7.21.3.2 - strncat: at most n characters of from, up to its null character, appended to to, and a
// null character after them whatever n is.

#include <string.h>

extern "C" char *strncat(char *to, const char *from, size_t n)
{
    char *end = to;
    while (*end) end++;
    while (n > 0 && *from) {
        *end++ = *from++;
        n--;
    }
    *end = '\0';
    return to;
}

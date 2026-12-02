// Spec: ISO C99 7.24.4.6.1 - wcslen: the wide characters before the null wide character.

#include <wchar.h>

extern "C" size_t wcslen(const wchar_t *s)
{
    const wchar_t *end = s;
    while (*end) end++;
    return static_cast<size_t>(end - s);
}

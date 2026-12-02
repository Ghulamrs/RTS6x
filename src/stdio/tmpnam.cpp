// Spec: ISO C 7.19.4.4 - tmpnam: a file name that is not the name of an existing file, a new one at each call up
// to TMP_MAX; written into s (L_tmpnam bytes at least) or, with none given, into an array of tmpnam's own that
// the next call overwrites. Null when no such name is found. The names are tmpfile's own kind, with a number:
// "t<number>.tmp" - three digits of base 62 hold TMP_MAX of them.

#include <stdio.h>

namespace {

unsigned next;
char own[L_tmpnam];

void write(char *name, unsigned n)
{
    static const char digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    char *p = name;
    *p++ = 't';
    *p++ = digits[n / (62 * 62) % 62];
    *p++ = digits[n / 62 % 62];
    *p++ = digits[n % 62];
    *p++ = '.'; *p++ = 't'; *p++ = 'm'; *p++ = 'p';
    *p = '\0';
}

}

extern "C" char *tmpnam(char *s)
{
    char *name = s ? s : own;
    for (unsigned tried = 0; tried < TMP_MAX; tried++) {
        write(name, next);
        next = (next + 1) % TMP_MAX;
        FILE *there = fopen(name, "rb");
        if (!there) return name;
        fclose(there);
    }
    return 0;
}

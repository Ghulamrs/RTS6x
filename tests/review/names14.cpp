/* RTS6x 1.4's names (2026-11-18): the C90 and C99 library functions the conformance suite's run on the C6747
   found missing - what each one answers, not only that it links. Run by c6747.ps1 against names14.expected. */
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static int order[4], count;
static void first(void) { order[count++] = 1; }
static void second(void) { order[count++] = 2; }
static void last(void) { order[count++] = 3; printf("quick: %d %d %d\n", order[0], order[1], order[2]); fflush(stdout); }
static void never(void) { printf("atexit ran: wrong\n"); }

static int scan3(const char *text, const char *format, ...)
{
    va_list args;
    int n;
    va_start(args, format);
    n = vsscanf(text, format, args);
    va_end(args);
    return n;
}

int main(void)
{
    char buffer[32], name1[L_tmpnam], name2[L_tmpnam];
    wchar_t wide[8];
    static const wchar_t hello[] = { 'h', 'e', 'l', 'l', 'o', 0 };
    static const wchar_t beyond[] = { 'a', 0x263A, 0 };
    imaxdiv_t d;
    fpos_t at;
    FILE *f;
    char *end;
    int a, b;
    double x;
    size_t n;

    printf("llabs: %lld %lld\n", llabs(-9000000000LL), llabs(7LL));

    strcpy(buffer, "ab");
    strncat(buffer, "cdef", 2);
    printf("strncat: %s", buffer);
    strncat(buffer, "xy", 9);
    printf(" %s", buffer);
    strncat(buffer, "zz", 0);
    printf(" %s\n", buffer);

    memset(buffer, '#', sizeof buffer);
    n = strxfrm(buffer, "collate", 4);
    printf("strxfrm: %u %.3s|%d", (unsigned)n, buffer, buffer[3]);
    n = strxfrm(buffer, "abc", sizeof buffer);
    printf(" %u %s %u\n", (unsigned)n, buffer, (unsigned)strxfrm(0, "seven77", 0));

    printf("wcslen: %u %u\n", (unsigned)wcslen(hello), (unsigned)wcslen(hello + 5));

    n = mbstowcs(wide, "wide", 8);
    printf("mbstowcs: %u %d %d %d", (unsigned)n, (int)wide[0], (int)wide[3], (int)wide[4]);
    wide[2] = 'Q';
    n = mbstowcs(wide, "wide", 2);
    printf(" %u %d %u\n", (unsigned)n, (int)wide[2], (unsigned)mbstowcs(0, "count", 0));

    wide[0] = 0;
    a = mbtowc(wide, "z", 1);
    b = (int)wide[0];
    printf("mbtowc: %d %d", a, b);
    a = mbtowc(wide, "", 1);
    b = mbtowc(wide, "z", 0);
    printf(" %d %d %d\n", a, b, mbtowc(0, 0, 0));

    buffer[0] = '?';
    a = wctomb(buffer, (wchar_t)'k');
    printf("wctomb: %d %c %d %d\n", a, buffer[0], wctomb(buffer, (wchar_t)0x263A), wctomb(0, (wchar_t)'k'));

    memset(buffer, '#', sizeof buffer);
    n = wcstombs(buffer, hello, sizeof buffer);
    printf("wcstombs: %u %s", (unsigned)n, buffer);
    memset(buffer, '#', sizeof buffer);
    n = wcstombs(buffer, hello, 3);
    printf(" %u %.3s%c %u", (unsigned)n, buffer, buffer[3], (unsigned)wcstombs(0, hello, 0));
    a = (int)wcstombs(buffer, beyond, sizeof buffer);
    printf(" %d\n", a);

    x = nexttoward(1.0, 2.0L);
    printf("nexttoward: %d %d %d\n", x > 1.0, nexttoward(1.0, 0.0L) < 1.0, nexttoward(3.0, 3.0L) == 3.0);

    d = imaxdiv(-7, 2);
    printf("imax: %lld %lld %lld", (long long)imaxabs(-5000000000LL), (long long)d.quot, (long long)d.rem);
    printf(" %lld %c", (long long)strtoimax("-123456789012x", &end, 10), *end);
    errno = 0;
    printf(" %llu %d\n", (unsigned long long)strtoumax("ffffffffffffffffff", &end, 16), errno == ERANGE);

    a = b = 0;
    n = (size_t)scan3("12 34 tail", "%d %d %31s", &a, &b, buffer);
    printf("vsscanf: %u %d %d %s\n", (unsigned)n, a, b, buffer);

    tmpnam(name1);
    f = fopen(name1, "w+");
    printf("tmpnam: %d %d", f != 0, (int)strlen(name1) < L_tmpnam);
    tmpnam(name2);
    printf(" %d %d\n", strcmp(name1, name2) != 0, tmpnam(0) != 0);

    printf("setvbuf: %d %d", setvbuf(f, 0, _IONBF, 0), setvbuf(f, buffer, _IOFBF, sizeof buffer));
    printf(" %d\n", setvbuf(f, 0, 12345, 0) != 0);
    setbuf(f, 0);

    fputs("0123456789", f);
    rewind(f);
    fgetc(f); fgetc(f); fgetc(f);
    a = fgetpos(f, &at);
    b = fgetc(f);
    fgetc(f); fgetc(f);
    printf("fgetpos: %d %c", a, b);
    a = fsetpos(f, &at);
    printf(" %d %c\n", a, fgetc(f));
    fclose(f);
    remove(name1);

    atexit(never);
    a = at_quick_exit(last);
    b = at_quick_exit(second);
    printf("at_quick_exit: %d %d %d\n", a, b, at_quick_exit(first));
    fflush(stdout);
    quick_exit(5);
    printf("after quick_exit: wrong\n");
    return 0;
}

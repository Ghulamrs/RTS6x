// Spec: ISO C99 7.19.6.14 - vsscanf, sscanf with a va_list: the string read, whose end is the end of the input.

#include <stdio.h>
#include <stdarg.h>
#include "Scanner.h"

extern "C" int vsscanf(const char *s, const char *format, va_list args)
{
    rts6x::InputSource in(s);
    return rts6x::Scanner(in, &args).run(format);
}

// Spec: ISO C99 7.19.6.11 - vscanf, scanf with a va_list: the standard input read.

#include <stdio.h>
#include <stdarg.h>
#include "Scanner.h"

extern "C" int vscanf(const char *format, va_list args)
{
    rts6x::InputSource in(stdin);
    return rts6x::Scanner(in, &args).run(format);
}

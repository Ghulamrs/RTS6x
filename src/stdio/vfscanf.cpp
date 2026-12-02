// Spec: ISO C99 7.19.6.9 - vfscanf, fscanf with a va_list. The stream is a void pointer here as in <stdarg.h>,
// which declares the function without <stdio.h>'s FILE.

#include <stdio.h>
#include <stdarg.h>
#include "Scanner.h"

extern "C" int vfscanf(void *stream, const char *format, va_list args)
{
    rts6x::InputSource in(static_cast<FILE *>(stream));
    return rts6x::Scanner(in, &args).run(format);
}

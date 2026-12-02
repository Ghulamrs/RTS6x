// Spec: ISO C 7.19.9.3 - fsetpos: the stream put back where fgetpos found it, the end-of-file indicator cleared
// and ungetc's characters dropped, as fseek does; zero, or non-zero.

#include <stdio.h>

extern "C" int fsetpos(FILE *stream, const fpos_t *position)
{
    return fseek(stream, *position, SEEK_SET);
}

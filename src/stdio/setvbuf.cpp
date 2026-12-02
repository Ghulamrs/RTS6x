// Spec: ISO C 7.19.5.6 - setvbuf: how a stream is buffered - _IOFBF, _IOLBF or _IONBF - and an array it may use.
// RTS6x's streams write to the host as each write is made and read through a buffer of their own (Stream.h), so
// nothing a mode asks for is left undone and the array, which a stream "may" use, is not: zero for an open stream
// and a mode that is one of the three, non-zero otherwise (an array of no size among them).

#include <stdio.h>
#include "Stream.h"

extern "C" int setvbuf(FILE *stream, char *buffer, int mode, size_t size)
{
    if (!stream || !(stream->flags & rts6x::Stream::Open)) return -1;
    if (mode != _IOFBF && mode != _IOLBF && mode != _IONBF) return -1;
    if (buffer && size == 0 && mode != _IONBF) return -1;
    return 0;
}

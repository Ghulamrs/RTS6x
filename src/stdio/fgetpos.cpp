// Spec: ISO C 7.19.9.1 - fgetpos: the stream's position stored for fsetpos; zero, or non-zero and errno where the
// position cannot be told. An fpos_t is the position ftell answers.

#include <stdio.h>

extern "C" int fgetpos(FILE *stream, fpos_t *position)
{
    long at = ftell(stream);
    if (at == -1L) return -1;
    *position = at;
    return 0;
}

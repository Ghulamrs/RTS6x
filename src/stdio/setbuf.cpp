// Spec: ISO C 7.19.5.5 - setbuf: setvbuf with _IOFBF and BUFSIZ for an array, _IONBF for none, its answer not given.

#include <stdio.h>

extern "C" void setbuf(FILE *stream, char *buffer)
{
    (void)setvbuf(stream, buffer, buffer ? _IOFBF : _IONBF, BUFSIZ);
}

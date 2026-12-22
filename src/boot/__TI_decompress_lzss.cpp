// Spec: SPRAB89B 18.3 - __TI_decompress_lzss, the handler lnk6x names in the handler table by that name
// under --cinit_compression=lzss.

#include "Decompressor.h"

extern "C" void __TI_decompress_lzss(const unsigned char *source, unsigned char *destination)
{
    rts6x::Decompressor::lzss(source, destination);
}

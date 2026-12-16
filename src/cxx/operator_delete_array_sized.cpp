// Spec: ISO C++14 18.6.1.1/14 and 18.6.1.2/13 - operator delete[](void *, std::size_t), the sized deallocation
// TI's cl6x 8.5.0 calls for C++ (_ZdaPvj); the size is not needed here. RTS6x 1.10 had none, so cl6x 8.5.0's
// C++ objects did not link (RTS6x 1.11, 2026-12-16).

#include <stddef.h>
#include <stdlib.h>
#include "Allocation.h"

void operator delete[](void *p, size_t) throw()
{
    free(p);
}

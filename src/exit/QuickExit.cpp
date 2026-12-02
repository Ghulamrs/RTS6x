// Spec: ISO C11 7.22.4.3 and 7.22.4.7 - the list at_quick_exit fills and quick_exit empties from the end; the
// first 32 have a place of their own, the rest one from malloc.

#include <stdlib.h>
#include "QuickExit.h"
#include "Termination.h"

namespace rts6x {

QuickExit::Chunk QuickExit::first_;
QuickExit::Chunk *QuickExit::last_;

int QuickExit::add(void (*function)(void))
{
    if (!last_) last_ = &first_;
    if (last_->count == ChunkSize) {
        Chunk *c = static_cast<Chunk *>(malloc(sizeof(Chunk)));
        if (!c) return -1;
        c->older = last_;
        c->count = 0;
        last_ = c;
    }
    last_->functions[last_->count++] = function;
    return 0;
}

void QuickExit::run(int status)
{
    while (last_) {
        if (last_->count == 0) {
            last_ = last_->older;
            continue;
        }
        void (*f)(void) = last_->functions[--last_->count];
        f();
    }
    __rts6x_halt(status);
}

}  // namespace rts6x

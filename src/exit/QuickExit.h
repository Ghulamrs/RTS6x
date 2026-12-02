// Spec: ISO C11 7.22.4.3 and 7.22.4.7, ISO C++11 18.5/10-13 - at_quick_exit registers a function (at least 32),
// and quick_exit calls them, last registered first, then ends the program as _Exit does: no atexit function, no
// object destroyed, no stream written. A list of its own, apart from atexit's.
#ifndef RTS6X_QUICKEXIT_H
#define RTS6X_QUICKEXIT_H

namespace rts6x {

class QuickExit {
public:
    // A function for quick_exit to call; 0, or non-zero when there is no memory for it.
    static int add(void (*function)(void));
    // Calls the list, last first - a function it calls may register another, which is called too - then stops.
    static void run(int status);

private:
    enum { ChunkSize = 32 };
    struct Chunk {
        void (*functions[ChunkSize])(void);
        Chunk *older;
        int count;
    };
    static Chunk first_;
    static Chunk *last_;
};

}  // namespace rts6x

#endif

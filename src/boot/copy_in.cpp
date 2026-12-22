// Spec: TI's cpy_tbl.h and SPRU186 (linker-generated copy tables) - copy_in(table) copies each section a
// table(name) or table(BINIT) of the command file lists from where it is loaded to where it runs. The
// table: a 16-bit record size (12) and record count, then load address, run address and size for each.
// A size of 0 is a compressed section: its first load byte indexes the handler table, as .cinit's do.

extern "C" {
extern const unsigned char *const __rts6x_bounds[5];
void copy_in(const void *table);
}

extern "C" void copy_in(const void *table)
{
    const unsigned char *t = static_cast<const unsigned char *>(table);
    unsigned records = t[2] | (t[3] << 8);
    const unsigned char *r = t + 4;
    for (unsigned k = 0; k < records; k++, r += 12) {
        const unsigned char *load = reinterpret_cast<const unsigned char *>(r[0] | (r[1] << 8) | (r[2] << 16) | ((unsigned)r[3] << 24));
        unsigned char *run = reinterpret_cast<unsigned char *>(r[4] | (r[5] << 8) | (r[6] << 16) | ((unsigned)r[7] << 24));
        unsigned size = r[8] | (r[9] << 8) | (r[10] << 16) | ((unsigned)r[11] << 24);
        if (size != 0) {
            if (load != run) for (unsigned i = 0; i < size; i++) run[i] = load[i];
            continue;
        }
        const unsigned char *slot = __rts6x_bounds[2] + 4 * load[0];       // the handler table
        typedef void (*Handler)(const unsigned char *source, unsigned char *destination);
        Handler h = reinterpret_cast<Handler>(slot[0] | (slot[1] << 8) | (slot[2] << 16) | ((unsigned)slot[3] << 24));
        h(load + 1, run);
    }
}

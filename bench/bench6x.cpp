/* bench6x.cpp - how fast GRIDE's C6747 toolchain is, against TI's (bench6x.ps1; docs\Runtime_Design.md 11).
 * One test is compiled in at a time, chosen by -DTEST=<number> - the simulator hands a program no arguments -
 * and the program prints the test's name and a check of the work it did, so that two builds are seen to have
 * done the same. The cycles are the simulator's, from main to exit. The source is C++03 that is C++11 as well:
 * TI's cl6x 8.2 reads no more.
 *
 * Tests 1-19 are the library's (RTS6x against TI's rts6740): the work is in the functions called.
 * Tests 20-40 are the compiler's (cpp11 against cl6x): the work is in the code the compiler wrote.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <cmath>

#ifndef TEST
#define TEST 1
#endif

static int one = 1;                     /* 1, which the compiler cannot know: main may make it 2 */
static unsigned check;

static unsigned mix(unsigned h, unsigned v) { return (h ^ v) * 16777619u; }
static unsigned text(unsigned h, const char *s) { while (*s) h = mix(h, (unsigned char)*s++); return h; }
static unsigned real(unsigned h, double d) { char b[40]; sprintf(b, "%.9g", d); return text(h, b); }

static char buffer[8192], other[8192];
static int numbers[4096];
static double reals[1024], more[1024];

static unsigned next = 12345u;
static unsigned rnd() { next = next * 1103515245u + 12345u; return (next >> 8) & 0xffffffu; }

/* ---- the library ---- */

#if TEST == 1
static const char *name = "printf-int";
static void run() {
    for (int i = 0; i < 1500; i++) { sprintf(buffer, "%d %u %x %ld|%5d|%-7d|%05d", i * 7919 - 400000, i * 31u, i * 2654435u, i * 100003L, i, -i, i); check = text(check, buffer); }
}
#elif TEST == 2
static const char *name = "printf-float";
static void run() {
    for (int i = 0; i < 300; i++) { double d = (i - 150) * 3.14159265358979 * one; sprintf(buffer, "%f %e %g %.3f %10.4e", d, d * 1e10, d / 7, d, d * d); check = text(check, buffer); }
}
#elif TEST == 3
static const char *name = "printf-string";
static void run() {
    for (int i = 0; i < 2000; i++) { sprintf(buffer, "%s|%12s|%-12s|%c|%.3s", "a string of some length", "right", "left", 'a' + i % 26, "truncated"); check = text(check, buffer); }
}
#elif TEST == 4
static const char *name = "sscanf-int";
static void run() {
    for (int i = 0; i < 800; i++) { int a, b; unsigned c; long d; sprintf(buffer, "%d %d %x %ld", i * 13, -i, i * 977u, i * 65537L); sscanf(buffer, "%d %d %x %ld", &a, &b, &c, &d); check = mix(check, (unsigned)(a + b) ^ c ^ (unsigned)d); }
}
#elif TEST == 5
static const char *name = "strtod";
static void run() {
    static const char *const in[8] = { "3.14159265358979", "-2.5e-3", "1e22", "123456789.127", "0.000001", "6.02214076e23", "17", "-0.5" };
    for (int i = 0; i < 1600; i++) check = real(check, strtod(in[i & 7], 0) * (i + one));
}
#elif TEST == 6
static const char *name = "strtol-atoi";
static void run() {
    static const char *const in[8] = { "0", "-1", "2147483647", "  42", "0x7fff", "-99999", "1234567", "077" };
    for (int i = 0; i < 12000; i++) check = mix(check, (unsigned)strtol(in[i & 7], 0, 0) + (unsigned)atoi(in[(i + 3) & 7]));
}
#elif TEST == 7
static const char *name = "memcpy-16";
static void run() {
    for (int i = 0; i < 8192; i++) buffer[i] = (char)(i * 7);
    for (int i = 0; i < 40000; i++) memcpy(other + ((i * 16) & 4095), buffer + ((i * 48) & 4095), 16 * one);
    for (int i = 0; i < 8192; i += 64) check = mix(check, (unsigned char)other[i]);
}
#elif TEST == 8
static const char *name = "memcpy-4096";
static void run() {
    for (int i = 0; i < 8192; i++) buffer[i] = (char)(i * 7);
    for (int i = 0; i < 600; i++) memcpy(other + (i & 7), buffer + (i & 15), 4096 * one);
    for (int i = 0; i < 8192; i += 64) check = mix(check, (unsigned char)other[i]);
}
#elif TEST == 9
static const char *name = "memset-memmove";
static void run() {
    for (int i = 0; i < 600; i++) { memset(buffer + (i & 3), i, 4096 * one); memmove(buffer + 100, buffer + 60 + (i & 31), 2000 * one); }
    for (int i = 0; i < 8192; i += 64) check = mix(check, (unsigned char)buffer[i]);
}
#elif TEST == 10
static const char *name = "strings";
static void run() {
    for (int i = 0; i < 199; i++) buffer[i] = (char)('a' + i % 23);
    buffer[199] = 0;
    for (int i = 0; i < 3000; i++) {
        strcpy(other, buffer + (i & 63));
        check = mix(check, (unsigned)strlen(other) + (unsigned)(strcmp(other, buffer + ((i + 1) & 63)) > 0) + (unsigned)(strchr(other, 'w') - other) + (unsigned)(strstr(other, "uvw") != 0));
    }
}
#elif TEST == 11
static const char *name = "qsort";
static int order(const void *a, const void *b) { int x = *(const int *)a, y = *(const int *)b; return x < y ? -1 : x > y; }
static void run() {
    for (int r = 0; r < 4; r++) {
        for (int i = 0; i < 3000; i++) numbers[i] = (int)rnd();
        qsort(numbers, 3000, sizeof(int), order);
        for (int i = 0; i < 3000; i += 100) check = mix(check, (unsigned)numbers[i]);
        int key = numbers[1234];
        check = mix(check, (unsigned)((int *)bsearch(&key, numbers, 3000, sizeof(int), order) != 0));
    }
}
#elif TEST == 12
static const char *name = "malloc-free";
static void run() {
    static void *held[256];
    for (int i = 0; i < 30000; i++) {
        int at = (int)(rnd() & 255);
        if (held[at]) { free(held[at]); held[at] = 0; }
        else { held[at] = malloc(16 + (rnd() & 1023)); *(int *)held[at] = i; check = mix(check, (unsigned)i); }
    }
    for (int i = 0; i < 256; i++) free(held[i]);
}
#elif TEST == 13
static const char *name = "sin-cos";
static void run() { double s = 0; for (int i = 0; i < 4000; i++) s += sin(i * 0.37 * one) * cos(i * 0.11); check = real(check, s); }
#elif TEST == 14
static const char *name = "exp-log";
static void run() { double s = 0; for (int i = 1; i < 4000; i++) s += log(i * 1.7 * one) + exp(i * 0.002); check = real(check, s); }
#elif TEST == 15
static const char *name = "sqrt-pow";
static void run() { double s = 0; for (int i = 1; i < 3000; i++) s += sqrt(i * 1.3 * one) + pow(i * 0.01, 1.5) + atan2(i * 1.0, 300.0); check = real(check, s); }
#elif TEST == 16
static const char *name = "divide-int";
static void run() {
    unsigned s = 0;
    for (int i = 1; i < 60000; i++) { int n = (int)rnd() - 8000000, d = (i & 1023) + one; s += (unsigned)(n / d) + (unsigned)(n % d) + (unsigned)n / (unsigned)(d + 6); }
    check = mix(check, s);
}
#elif TEST == 17
static const char *name = "divide-long-long";
static void run() {
    unsigned long long s = 0;
    for (int i = 1; i < 12000; i++) { long long n = (long long)rnd() * (long long)rnd() - 70000000000LL; long long d = (i * 977) + one; s += (unsigned long long)(n / d) + (unsigned long long)(n % d) + (unsigned long long)n * 3u; }
    check = mix(check, (unsigned)s ^ (unsigned)(s >> 32));
}
#elif TEST == 18
static const char *name = "file-write-read";
static void run() {
    FILE *f = fopen("bench6x.tmp", "wb");
    if (!f) { check = 1; return; }
    for (int i = 0; i < 2000; i++) fprintf(f, "line %d of the file\n", i);
    fclose(f);
    f = fopen("bench6x.tmp", "rb");
    if (!f) { check = 2; return; }
    while (fgets(buffer, 200, f)) check = text(check, buffer);
    fclose(f);
    remove("bench6x.tmp");
}
#elif TEST == 19
static const char *name = "float-single";
static void run() { float s = 0; for (int i = 1; i < 6000; i++) s += std::sqrt(i * 1.25f * one) / (i + 0.5f) + std::sin(i * 0.01f); check = real(check, s); }

/* ---- the compiler ---- */

#elif TEST == 20
static const char *name = "sieve";
static void run() {
    for (int r = 0; r < 12; r++) {
        int count = 0;
        for (int i = 0; i < 8190; i++) buffer[i] = 1;
        for (int i = 0; i < 8190; i++) if (buffer[i]) { int prime = i + i + 3; for (int k = i + prime; k < 8190; k += prime) buffer[k] = 0; count++; }
        check = mix(check, (unsigned)count);
    }
}
#elif TEST == 21
static const char *name = "dot-product-int";
static void run() {
    static short a[2048], b[2048];
    for (int i = 0; i < 2048; i++) { a[i] = (short)(i * 3 - 1000); b[i] = (short)(700 - i); }
    int s = 0;
    for (int r = 0; r < 150; r++) { int t = 0; a[r] = (short)(a[r] + one); for (int i = 0; i < 2048; i++) t += a[i] * b[i]; s += t + r; }
    check = mix(check, (unsigned)s);
}
#elif TEST == 22
static const char *name = "dot-product-double";
static void run() {
    for (int i = 0; i < 1024; i++) { reals[i] = i * 0.25 - 100; more[i] = 50 - i * 0.125; }
    double s = 0;
    for (int r = 0; r < 150; r++) { double t = 0; reals[r] += one; for (int i = 0; i < 1024; i++) t += reals[i] * more[i]; s += t; }
    check = real(check, s);
}
#elif TEST == 23
static const char *name = "matrix-multiply";
static void run() {
    static double a[24][24], b[24][24], c[24][24];
    for (int i = 0; i < 24; i++) for (int j = 0; j < 24; j++) { a[i][j] = i + j * 0.5; b[i][j] = i - j * 0.25; }
    for (int r = 0; r < 6; r++)
        for (int i = 0; i < 24; i++) for (int j = 0; j < 24; j++) { double t = 0; for (int k = 0; k < 24; k++) t += a[i][k] * b[k][j]; c[i][j] = t + r; }
    check = real(check, c[7][11] + c[23][23]);
}
#elif TEST == 24
static const char *name = "crc32";
static void run() {
    static unsigned table[256];
    for (unsigned n = 0; n < 256; n++) { unsigned c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1; table[n] = c; }
    for (int i = 0; i < 8192; i++) buffer[i] = (char)(i * 31 + (i >> 5));
    unsigned c = 0xffffffffu;
    for (int r = 0; r < 12; r++) for (int i = 0; i < 8192; i++) c = table[(c ^ (unsigned char)buffer[i]) & 255] ^ (c >> 8);
    check = mix(check, c);
}
#elif TEST == 25
static const char *name = "insertion-sort";
static void run() {
    for (int r = 0; r < 3; r++) {
        for (int i = 0; i < 700; i++) numbers[i] = (int)rnd();
        for (int i = 1; i < 700; i++) { int v = numbers[i], j = i - 1; while (j >= 0 && numbers[j] > v) { numbers[j + 1] = numbers[j]; j--; } numbers[j + 1] = v; }
        check = mix(check, (unsigned)numbers[350]);
    }
}
#elif TEST == 26
static const char *name = "recursion";
static int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
static void run() { check = mix(check, (unsigned)fib(22 + one)); }
#elif TEST == 27
static const char *name = "byte-loops";
static void run() {
    for (int i = 0; i < 4096; i++) buffer[i] = (char)('a' + i % 26);
    unsigned s = 0;
    for (int r = 0; r < 60; r++) {
        for (int i = 0, j = 4095; i < j; i++, j--) { char t = buffer[i]; buffer[i] = buffer[j]; buffer[j] = t; }
        for (int i = 0; i < 4096; i++) { char c = buffer[i]; if (c >= 'a' && c <= 'z') c = (char)(c - 32); else if (c >= 'A' && c <= 'Z') c = (char)(c + 32); buffer[i] = c; s += (unsigned char)c; }
    }
    check = mix(check, s);
}
#elif TEST == 28
static const char *name = "struct-copy";
struct Record { int id; double value; char tag[20]; short a, b; };
static Record records[256], sorted[256];
static void run() {
    for (int i = 0; i < 256; i++) { records[i].id = (int)rnd(); records[i].value = i * 1.5; records[i].a = (short)i; records[i].b = (short)-i; records[i].tag[0] = (char)i; }
    unsigned s = 0;
    for (int r = 0; r < 120; r++) { for (int i = 0; i < 256; i++) sorted[255 - i] = records[i]; for (int i = 0; i < 256; i++) { Record t = sorted[i]; t.id += r; records[i] = t; } s += (unsigned)records[r].id; }
    check = mix(check, s);
}
#elif TEST == 29
static const char *name = "polynomial-double";
static void run() {
    double s = 0;
    for (int i = 0; i < 40000; i++) { double x = i * 0.0001 * one; s += ((((1.5 * x - 2.25) * x + 3.125) * x - 0.5) * x + 7.0) / (x + 1.0); }
    check = real(check, s);
}
#elif TEST == 30
static const char *name = "bit-twiddling";
static void run() {
    unsigned s = 0;
    for (unsigned i = 1; i < 60000; i++) { unsigned v = i * 2654435761u; unsigned c = 0; for (unsigned w = v; w; w &= w - 1) c++; s += c + ((v << 7) | (v >> 25)) + (v >> (i & 15)); }
    check = mix(check, s);
}
#elif TEST == 31
static const char *name = "long-long-arithmetic";
static void run() {
    unsigned long long h = 1469598103934665603ULL;
    for (int i = 0; i < 60000; i++) { h ^= (unsigned)i; h *= 1099511628211ULL; h += h >> 29; h -= (unsigned long long)i << 33; }
    check = mix(check, (unsigned)h ^ (unsigned)(h >> 32));
}
#elif TEST == 32
static const char *name = "switch-and-calls";
static int step(int op, int v) {
    switch (op) { case 0: return v + 3; case 1: return v * 5; case 2: return v ^ 0x55; case 3: return v >> 1; case 4: return -v; case 5: return v | 1; case 6: return v - 9; default: return v + op; }
}
static void run() { int v = one; for (int i = 0; i < 120000; i++) v = step(i & 7, v) & 0xfffff; check = mix(check, (unsigned)v); }
#elif TEST == 33
static const char *name = "virtual-calls";
struct Shape { virtual ~Shape() {} virtual int area(int k) const = 0; };
struct Square : Shape { int s; Square(int s) : s(s) {} int area(int k) const { return s * s + k; } };
struct Oblong : Shape { int w, h; Oblong(int w, int h) : w(w), h(h) {} int area(int k) const { return w * h - k; } };
static void run() {
    Square a(3); Oblong b(4, 5); Square c(7); Oblong d(2, 9);
    const Shape *all[4] = { &a, &b, &c, &d };
    unsigned s = 0;
    for (int i = 0; i < 150000; i++) s += (unsigned)all[i & 3]->area(i);
    check = mix(check, s);
}
#elif TEST == 34
static const char *name = "new-delete";
struct Node { Node *next; int v; Node(int v, Node *n) : next(n), v(v) {} };
static void run() {
    unsigned s = 0;
    for (int r = 0; r < 60; r++) {
        Node *head = 0;
        for (int i = 0; i < 200; i++) head = new Node(i + r, head);
        while (head) { Node *n = head->next; s += (unsigned)head->v; delete head; head = n; }
    }
    check = mix(check, s);
}
#elif TEST == 35
static const char *name = "small-class-inline";
class Vec { double x, y, z; public: Vec(double x, double y, double z) : x(x), y(y), z(z) {} Vec operator+(const Vec &o) const { return Vec(x + o.x, y + o.y, z + o.z); } Vec operator*(double k) const { return Vec(x * k, y * k, z * k); } double dot(const Vec &o) const { return x * o.x + y * o.y + z * o.z; } };
static void run() {
    Vec p(1, 2, 3), v(0.5, -0.25, 0.125);
    double s = 0;
    for (int i = 0; i < 30000; i++) { p = p + v * (0.001 * one); s += p.dot(v); }
    check = real(check, s);
}
#elif TEST == 36
static const char *name = "throw-catch";
struct Failure { int code; Failure(int c) : code(c) {} };
struct Guard { unsigned *at; Guard(unsigned *a) : at(a) {} ~Guard() { ++*at; } };
static int risky(int i, unsigned *n) { Guard g(n); if ((i & 3) == 0) throw Failure(i); return i; }
static void run() {
    unsigned s = 0, destroyed = 0;
    for (int i = 0; i < 1200; i++) { try { s += (unsigned)risky(i, &destroyed); } catch (const Failure &f) { s ^= (unsigned)f.code; } }
    check = mix(check, s + destroyed);
}
#elif TEST == 37
static const char *name = "calls-with-cleanups";
struct Guard { unsigned *at; Guard(unsigned *a) : at(a) {} ~Guard() { ++*at; } };
static int safe(int i, unsigned *n) { Guard g(n); return (i * 7) ^ (int)*n; }
static void run() {
    unsigned s = 0, destroyed = 0;
    for (int i = 0; i < 120000; i++) { try { s += (unsigned)safe(i, &destroyed); } catch (...) { s = 0; } }
    check = mix(check, s + destroyed);
}
#elif TEST == 38
static const char *name = "float-filter";
static void run() {
    static float x[1024], y[1024];
    for (int i = 0; i < 1024; i++) x[i] = (float)((i * 37) % 101) - 50.0f;
    float s = 0;
    for (int r = 0; r < 60; r++) {
        for (int i = 4; i < 1024; i++) y[i] = 0.4f * x[i] + 0.3f * x[i - 1] + 0.2f * x[i - 2] + 0.1f * x[i - 3] - 0.05f * y[i - 1];
        s += y[1023] + y[512];
    }
    check = real(check, s);
}
#elif TEST == 39
static const char *name = "pointer-chase";
struct Link { Link *next; int v; };
static Link links[2048];
static void run() {
    for (int i = 0; i < 2048; i++) { links[i].next = &links[(i * 1021 + 7) & 2047]; links[i].v = i; }
    unsigned s = 0; const Link *p = &links[0];
    for (int i = 0; i < 200000; i++) { s += (unsigned)p->v; p = p->next; }
    check = mix(check, s);
}
#elif TEST == 40
/* A device register read in a loop, as a driver polls one: the object is volatile, each read is a read. */
static const char *name = "volatile-register";
static volatile unsigned status = 0x5a;
static void run() {
    unsigned s = 0;
    for (int i = 0; i < 4096; i++) buffer[i] = (char)(i * 5);
    for (int r = 0; r < 40; r++) for (int i = 0; i < 4096; i++) { unsigned v = status; s += (v ^ (unsigned char)buffer[i]) + ((v >> 3) & (unsigned)i); }
    check = mix(check, s);
}
#else
#error "TEST is 1 to 40"
#endif

int main(int argc, char **)
{
    if (argc > 1) one = 2;          /* never so on the simulator, which the compiler does not know */
    check = 2166136261u;
    run();
    printf("%s %08x\n", name, check);
    return 0;
}

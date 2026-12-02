// Spec: ISO C++11 18.8.3.3-4 (terminate calls the handler; a handler must not return, and if it
// does the program still ends) and D.11.4 (unexpected calls its handler, by default terminate).
// The default handler (1.7, the user trial's G8) writes the buffered output, then says on stderr what was thrown and
// its what(), as libstdc++'s default handler says it, and the program ends as abort ends it:
//   terminate called after throwing an instance of 'std::runtime_error'
//     what():  cannot open beta

#include <stdio.h>
#include <string.h>
#include "Handlers.h"
#include "Exception.h"
#include "../cxx/Subobjects.h"
#include "../cxx/TypeInfo.h"
#include "../exit/Termination.h"

namespace rts6x {

std::terminate_handler Handlers::terminate_;
std::unexpected_handler Handlers::unexpected_;

std::terminate_handler Handlers::exchangeTerminate(std::terminate_handler next)
{
    std::terminate_handler old = terminate_;
    terminate_ = next;
    return old;
}

std::unexpected_handler Handlers::exchangeUnexpected(std::unexpected_handler next)
{
    std::unexpected_handler old = unexpected_;
    unexpected_ = next;
    return old;
}

namespace {

Subobjects bases;

// a <source-name> of the Itanium mangling ("13runtime_error") onto `to`; the text after it, or null
const char *sourceName(const char *m, char *to, size_t &used, size_t room)
{
    size_t n = 0;
    while (*m >= '0' && *m <= '9') n = n * 10 + static_cast<size_t>(*m++ - '0');
    if (n == 0 || strlen(m) < n || used + n + 1 >= room) return 0;
    memcpy(to + used, m, n);
    used += n;
    to[used] = 0;
    return m + n;
}

// A thrown type's name from its type_info's mangled one, as a program spells it: "St13runtime_error" is
// std::runtime_error, "N2io5errorE" io::error, "i" int, "PKc" char const *; a name this does not read (a
// template's) as mangled
void typeNameOf(const char *m, char *to, size_t room)
{
    static const struct { const char *code, *name; } simple[] = {
        { "i", "int" }, { "j", "unsigned int" }, { "l", "long" }, { "m", "unsigned long" }, { "s", "short" },
        { "t", "unsigned short" }, { "c", "char" }, { "a", "signed char" }, { "h", "unsigned char" }, { "f", "float" },
        { "d", "double" }, { "e", "long double" }, { "x", "long long" }, { "y", "unsigned long long" }, { "b", "bool" },
        { "w", "wchar_t" }, { "Pc", "char *" }, { "PKc", "char const *" }, { "Pv", "void *" }, { "Dn", "std::nullptr_t" } };
    for (size_t i = 0; i < sizeof simple / sizeof simple[0]; i++)
        if (strcmp(m, simple[i].code) == 0) { strncpy(to, simple[i].name, room - 1); to[room - 1] = 0; return; }
    size_t used = 0;
    to[0] = 0;
    const char *p = m;
    bool nested = *p == 'N';
    if (nested) p++;
    for (bool first = true;; first = false) {
        if (nested && *p == 'E' && p[1] == 0) return;
        if (!nested && !first && *p == 0) return;
        if (!first) { if (used + 3 >= room) break; to[used++] = ':'; to[used++] = ':'; to[used] = 0; }
        if (p[0] == 'S' && p[1] == 't') {
            if (used + 6 >= room) break;
            memcpy(to + used, "std::", 6);
            used += 5;
            p += 2;
        }
        p = sourceName(p, to, used, room);
        if (!p) break;
        if (!nested) { if (*p == 0) return; break; }
    }
    strncpy(to, m, room - 1);                   // not read: as mangled
    to[room - 1] = 0;
}

void say(const char *a, const char *b = "", const char *c = "")
{
    fputs(a, stderr);
    fputs(b, stderr);
    fputs(c, stderr);
}

void sayTerminating()
{
    fflush(0);
    Exception *e = Exception::uncaught() > 0 && Exception::raised_ ? Exception::raised_ : Exception::caught();
    if (!e || !e->type) { say("terminate called without an active exception\n"); return; }
    TypeInfo thrown(e->type);
    char name[200];
    typeNameOf(thrown.name()[0] == '*' ? thrown.name() + 1 : thrown.name(), name, sizeof name);
    say("terminate called after throwing an instance of '", name, "'\n");
    char *object = static_cast<char *>(e->object());
    if (strcmp(name, "char const *") == 0 || strcmp(name, "char *") == 0) {
        const char *text = *reinterpret_cast<const char *const *>(object);
        if (text) say("  the text:  ", text, "\n");
        return;
    }
    if (!thrown.isClass()) return;
    // a public std::exception in it: what() is its vtable's third entry, after the two destructors (Itanium 2.5.2)
    bases.collect(object, thrown);
    for (int i = 0; i < bases.count() && !bases.overflow(); i++) {
        const Subobjects::Entry &b = bases.at(i);
        const char *n = TypeInfo(b.type).name();
        if (!b.isPublic || strcmp(n[0] == '*' ? n + 1 : n, "St9exception") != 0) continue;
        typedef const char *(*What)(const void *);
        const char *said = (*reinterpret_cast<What const *const *>(b.address))[2](b.address);
        say("  what():  ", said ? said : "", "\n");
        return;
    }
}

}  // namespace

void Handlers::terminate()
{
    std::terminate_handler h = terminate_;
    if (h) { fflush(0); h(); }
    else sayTerminating();
    Termination::abort();
}

void Handlers::unexpected()
{
    std::unexpected_handler h = unexpected_;
    if (h) h();
    terminate();
}

}  // namespace rts6x

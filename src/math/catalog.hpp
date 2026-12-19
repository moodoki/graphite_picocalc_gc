#pragma once

#include <cstddef>
#include <cstdint>

namespace math {

// Typed function pointer union for constexpr catalog rows (keeps kCatalog in
// .rodata instead of .data SRAM on RP2040/RP2350).
struct FnPtr {
    union {
        std::nullptr_t none;
        double (*f0)();
        double (*f1)(double);
        double (*f2)(double, double);
        double (*f3)(double, double, double);
        double (*f4)(double, double, double, double);
    };
    constexpr FnPtr() : none(nullptr) {}
    constexpr FnPtr(std::nullptr_t) : none(nullptr) {}
    constexpr FnPtr(double (*f)()) : f0(f) {}
    constexpr FnPtr(double (*f)(double)) : f1(f) {}
    constexpr FnPtr(double (*f)(double, double)) : f2(f) {}
    constexpr FnPtr(double (*f)(double, double, double)) : f3(f) {}
    constexpr FnPtr(double (*f)(double, double, double, double)) : f4(f) {}
};

// One row per parser-callable function (task 2.26). Drives both engine
// registration (build_lookup) and the help catalog — one source of
// truth, so help cannot drift from the parser.
struct FnDescriptor {
    const char* name;       // "ncr"
    const char* signature;  // "ncr(n, r)" — must itself be parseable
    const char* summary;    // "Combinations: n choose r"
    FnPtr fn;               // Typed binding; active member matches arity when has_fn
    std::uint8_t arity;     // 0..4 for callable rows (TE_FUNCTION0 + arity)
    bool has_fn;            // false = help-only (list/matrix funcs)

    constexpr FnDescriptor(const char* n, const char* sig, const char* sum, std::nullptr_t,
                           std::uint8_t a)
        : name(n), signature(sig), summary(sum), fn(nullptr), arity(a), has_fn(false) {}
    constexpr FnDescriptor(const char* n, const char* sig, const char* sum, double (*f)(),
                           std::uint8_t a)
        : name(n), signature(sig), summary(sum), fn(f), arity(a), has_fn(f != nullptr) {}
    constexpr FnDescriptor(const char* n, const char* sig, const char* sum, double (*f)(double),
                           std::uint8_t a)
        : name(n), signature(sig), summary(sum), fn(f), arity(a), has_fn(f != nullptr) {}
    constexpr FnDescriptor(const char* n, const char* sig, const char* sum,
                           double (*f)(double, double), std::uint8_t a)
        : name(n), signature(sig), summary(sum), fn(f), arity(a), has_fn(f != nullptr) {}
    constexpr FnDescriptor(const char* n, const char* sig, const char* sum,
                           double (*f)(double, double, double), std::uint8_t a)
        : name(n), signature(sig), summary(sum), fn(f), arity(a), has_fn(f != nullptr) {}
    constexpr FnDescriptor(const char* n, const char* sig, const char* sum,
                           double (*f)(double, double, double, double), std::uint8_t a)
        : name(n), signature(sig), summary(sum), fn(f), arity(a), has_fn(f != nullptr) {}

    // Void address for tinyexpr's te_variable table (non-constexpr).
    void* te_address() const;
};

// Registration headroom for build_lookup's fixed-size table.
constexpr int kMaxCatalogEntries = 72;

// The full catalog, in display order.
const FnDescriptor* catalog(int* count);

// Scientific constants (4D.17): engine-bound as plain identifiers (no
// parens — TE_VARIABLE entries over the descriptors' own storage), and
// browsable/insertable via the home-screen `const` picker. Multi-char
// names so they can't shadow the a-z user variables.
struct ConstDescriptor {
    const char* name;     // Engine identifier ("clight")
    const char* symbol;   // Conventional symbol ("c")
    const char* summary;  // "Speed of light (m/s)"
    double value;
};

constexpr int kMaxConstants = 24;

const ConstDescriptor* constants(int* count);

}  // namespace math

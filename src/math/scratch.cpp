#include "math/scratch.hpp"

#ifndef NDEBUG
#include <cstdio>
#include <cstdlib>
#endif

namespace math::scratch {

namespace {
// The one backing allocation. 16-byte aligned so owners may overlay a
// Complex (two doubles) view. Zero-init (bss) like the private buffers it
// replaces.
alignas(16) std::uint8_t g_arena[kArenaBytes];

#ifndef NDEBUG
Owner g_owner = Owner::kNone;
int g_depth = 0;

const char* owner_name(Owner o) {
    switch (o) {
        case Owner::kNone:
            return "none";
        case Owner::kUnifiedVm:
            return "unified_vm";
        case Owner::kStats:
            return "stats";
        case Owner::kInfer:
            return "infer";
        case Owner::kMatops:
            return "matops";
        case Owner::kCas:
            return "cas";
        case Owner::kStatPlot:
            return "stat_plot";
        case Owner::kRenderPool:
            return "render_pool";
    }
    return "?";
}
#endif
}  // namespace

std::uint8_t* compute_region() {
    return g_arena;
}
std::uint8_t* listops_region() {
    return g_arena + kComputeBytes;
}

#ifndef NDEBUG
void assert_compute_free_or(Owner who) {
    if (g_owner != Owner::kNone && g_owner != who) {
        std::fprintf(stderr, "math::scratch overlap: %s attempted while held by %s (depth %d)\n",
                     owner_name(who), owner_name(g_owner), g_depth);
        std::abort();
    }
}

ComputeLease::ComputeLease(Owner who) : prev_(g_owner) {
    assert_compute_free_or(who);
    g_owner = who;
    ++g_depth;
}

ComputeLease::~ComputeLease() {
    --g_depth;
    g_owner = g_depth == 0 ? Owner::kNone : prev_;
}
#endif

}  // namespace math::scratch

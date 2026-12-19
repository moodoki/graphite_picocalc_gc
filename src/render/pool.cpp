#include "render/pool.hpp"

#include <cstdint>

#include "math/scratch.hpp"

namespace render {

namespace {
static_assert(kLayoutPoolSize <= math::scratch::kComputeBytes,
              "layout pool exceeds shared math compute region");

std::uint8_t* pool_base() {
    return math::scratch::compute_region();
}

std::size_t g_offset = 0;                 // node end, grows up
std::size_t g_scratch = kLayoutPoolSize;  // scratch end, grows down
}  // namespace

void pool_reset() {
    math::scratch::assert_compute_free_or(math::scratch::Owner::kRenderPool);
    g_offset = 0;
    g_scratch = kLayoutPoolSize;
}

void* pool_alloc(std::size_t bytes, std::size_t align) {
    math::scratch::assert_compute_free_or(math::scratch::Owner::kRenderPool);
    const std::size_t aligned = (g_offset + (align - 1)) & ~(align - 1);
    // Bounded by the scratch end, not the buffer end — the two ends share
    // one array and must not cross.
    if (aligned + bytes > g_scratch) {
        return nullptr;  // Out of pool; caller falls back to plain text
    }
    g_offset = aligned + bytes;
    return pool_base() + aligned;
}

std::size_t pool_scratch_mark() {
    return g_scratch;
}

void* pool_scratch_alloc(std::size_t bytes, std::size_t align) {
    math::scratch::assert_compute_free_or(math::scratch::Owner::kRenderPool);
    if (g_scratch < bytes) {
        return nullptr;
    }
    const std::size_t at = (g_scratch - bytes) & ~(align - 1);
    if (at < g_offset) {
        return nullptr;  // Would collide with the nodes
    }
    g_scratch = at;
    return pool_base() + at;
}

void pool_scratch_release(std::size_t mark) {
    g_scratch = mark;
}

std::size_t pool_used() {
    return g_offset;
}

}  // namespace render

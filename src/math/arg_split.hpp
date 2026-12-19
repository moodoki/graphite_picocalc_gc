#pragma once

#include <cstddef>

namespace math {

// Split `s[0..n)` on top-level commas outside `(...)` and `{...}` nesting.
// Writes slice pointers and lengths into `starts`/`lens` (up to `max_args`).
// Returns the argument count, or -1 if there are more than `max_args` args.
int split_args(const char* s, std::size_t n, const char** starts, std::size_t* lens, int max_args);

}  // namespace math
#include "math/arg_split.hpp"

namespace math {

int split_args(const char* s, std::size_t n, const char** starts, std::size_t* lens, int max_args) {
    int count = 0;
    int depth = 0;
    std::size_t arg_start = 0;
    for (std::size_t i = 0; i <= n; ++i) {
        const char c = i < n ? s[i] : ',';
        if (c == '(' || c == '{') {
            ++depth;
        } else if (c == ')' || c == '}') {
            --depth;
        } else if (c == ',' && depth == 0) {
            if (count == max_args) {
                return -1;
            }
            starts[count] = s + arg_start;
            lens[count] = i - arg_start;
            ++count;
            arg_start = i + 1;
        }
    }
    return count;
}

}  // namespace math
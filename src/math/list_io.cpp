#include "math/list_io.hpp"

#include <cstdint>
#include <cstring>

#include "platform/io_scratch.hpp"
#include "platform/storage.hpp"

namespace math {

namespace {

// Bump on layout change ("PCL3", ...): old images then fail to load
// and that list starts empty.
constexpr char kMagic[4] = {'P', 'C', 'L', '2'};

struct Header {
    char magic[4];
    uint8_t dtype;
    uint8_t reserved[3];
    uint32_t count;
};

constexpr int kChunkElements = 256;
// D70 lever A: view over the shared one-shot I/O region. Safe because only
// one store is ever saving or loading at a time.
static_assert(kChunkElements * sizeof(calc_t) <= platform::kIoScratchBytes,
              "list persistence chunk must fit the shared I/O scratch region");
calc_t* g_chunk = reinterpret_cast<calc_t*>(platform::io_scratch());
// Complex chunk (4D.24) aliases the same 2 KB budget: 128 elements/pass.
constexpr int kChunkComplex = kChunkElements / 2;

}  // namespace

bool save_pcl2_list(const platform::Storage& storage, const char* path, const Array& lst) {
    if (!storage.mounted()) {
        return false;
    }
    Header h = {};
    std::memcpy(h.magic, kMagic, sizeof(kMagic));
    h.dtype = static_cast<uint8_t>(lst.dtype());
    h.count = static_cast<uint32_t>(lst.size());
    if (!storage.write_file(path, reinterpret_cast<const uint8_t*>(&h), sizeof(h))) {
        return false;
    }
    const int n = lst.size();
    if (lst.dtype() == Dtype::kComplex) {
        auto* cbuf = reinterpret_cast<Complex*>(g_chunk);
        for (int at = 0; at < n; at += kChunkComplex) {
            const int m = n - at < kChunkComplex ? n - at : kChunkComplex;
            lst.read_range_c(at, m, cbuf);
            if (!storage.append_file(path, reinterpret_cast<const uint8_t*>(cbuf),
                                     static_cast<size_t>(m) * sizeof(Complex))) {
                return false;
            }
        }
        return true;
    }
    for (int at = 0; at < n; at += kChunkElements) {
        const int m = n - at < kChunkElements ? n - at : kChunkElements;
        lst.read_range(at, m, g_chunk);
        if (!storage.append_file(path, reinterpret_cast<const uint8_t*>(g_chunk),
                                 static_cast<size_t>(m) * sizeof(calc_t))) {
            return false;
        }
    }
    return true;
}

bool load_pcl2_list(const platform::Storage& storage, const char* path, Array& lst) {
    if (!storage.mounted()) {
        return false;
    }
    if (!storage.file_exists(path)) {
        return true;  // Nothing saved yet — loaded state is "empty"
    }
    Header h = {};
    if (storage.read_file_range(path, 0, reinterpret_cast<uint8_t*>(&h), sizeof(h)) !=
            static_cast<int>(sizeof(h)) ||
        std::memcmp(h.magic, kMagic, sizeof(kMagic)) != 0) {
        return true;  // Corrupt/old image: ignore it, keep this list empty
    }
    const bool complex = h.dtype == static_cast<uint8_t>(Dtype::kComplex);
    if ((h.dtype != static_cast<uint8_t>(Dtype::kDouble) && !complex) ||
        h.count >
            static_cast<uint32_t>(complex ? Array::kMaxComplexElements : Array::kMaxElements)) {
        return true;  // Unknown dtype / bad count: treat as corrupt
    }
    constexpr size_t kSlabElems = ArrayStore::kSlabBytes / sizeof(calc_t);
    if ((complex || h.count > kSlabElems) && !psram_backend::available()) {
        return false;  // Needs PSRAM, not up yet — let late-init retry
    }
    const int n = static_cast<int>(h.count);
    lst.clear();
    if (!lst.set_dtype(complex ? Dtype::kComplex : Dtype::kDouble) || !lst.resize(n)) {
        return false;
    }
    size_t off = sizeof(h);
    if (complex) {
        auto* cbuf = reinterpret_cast<Complex*>(g_chunk);
        for (int at = 0; at < n; at += kChunkComplex) {
            const int m = n - at < kChunkComplex ? n - at : kChunkComplex;
            const int bytes = m * static_cast<int>(sizeof(Complex));
            if (storage.read_file_range(path, off, reinterpret_cast<uint8_t*>(cbuf),
                                        static_cast<size_t>(bytes)) != bytes) {
                lst.clear();  // Truncated image: match matrices_persist.cpp
                return true;
            }
            lst.write_range_c(at, m, cbuf);
            off += static_cast<size_t>(bytes);
        }
        return true;
    }
    for (int at = 0; at < n; at += kChunkElements) {
        const int m = n - at < kChunkElements ? n - at : kChunkElements;
        const int bytes = m * static_cast<int>(sizeof(calc_t));
        if (storage.read_file_range(path, off, reinterpret_cast<uint8_t*>(g_chunk),
                                    static_cast<size_t>(bytes)) != bytes) {
            lst.clear();  // Truncated image: match matrices_persist.cpp
            return true;
        }
        lst.write_range(at, m, g_chunk);
        off += static_cast<size_t>(bytes);
    }
    return true;
}

}  // namespace math
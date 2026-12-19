// Named-list persistence (4D.13): a name-directory index
// (/picocalc/listdir.dat, magic PCN1) plus one data file per registry
// slot (/picocalc/nlist<idx>.dat) sharing the PCL2 reader/writer in
// list_io.cpp. Files are keyed by slot index, not name, so a rename only
// rewrites the small index.

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "platform/storage.hpp"
#include "math/list_io.hpp"
#include "math/named_lists.hpp"

namespace math {

namespace {

constexpr const char* kIndexPath = "/picocalc/listdir.dat";
constexpr char kIndexMagic[4] = {'P', 'C', 'N', '1'};

struct IndexImage {
    char magic[4];
    uint8_t used[NamedLists::kMax];
    char names[NamedLists::kMax][NamedLists::kMaxName + 1];
};

void path_for(int idx, char* buf, size_t cap) {
    std::snprintf(buf, cap, "/picocalc/nlist%d.dat", idx);
}

}  // namespace

bool NamedLists::save_index(platform::Storage& storage) const {
    if (!storage.mounted()) {
        return false;
    }
    IndexImage img = {};
    std::memcpy(img.magic, kIndexMagic, sizeof(kIndexMagic));
    for (int i = 0; i < kMax; ++i) {
        img.used[i] = used_[i] ? 1 : 0;
        std::snprintf(img.names[i], sizeof(img.names[i]), "%s", names_[i]);
    }
    return storage.write_file(kIndexPath, reinterpret_cast<const uint8_t*>(&img), sizeof(img));
}

bool NamedLists::save(platform::Storage& storage, int idx) const {
    if (!used(idx)) {
        return false;
    }
    // Session state is authoritative even if the write fails (SD down): gate
    // out any pending cold-boot retry so it cannot clobber this edit.
    loaded_[idx] = true;
    char path[32];
    path_for(idx, path, sizeof(path));
    return save_pcl2_list(storage, path, lists_[idx]);
}

void NamedLists::remove_file(platform::Storage& storage, int idx) const {
    if (!storage.mounted()) {
        return;
    }
    char path[32];
    path_for(idx, path, sizeof(path));
    if (storage.file_exists(path)) {
        storage.delete_file(path);
    }
}

bool NamedLists::load(platform::Storage& storage) {
    if (!storage.mounted()) {
        return false;
    }
    if (!index_loaded_) {
        IndexImage img = {};
        const int n = storage.read_file(kIndexPath, reinterpret_cast<uint8_t*>(&img), sizeof(img));
        if (n == static_cast<int>(sizeof(img)) &&
            std::memcmp(img.magic, kIndexMagic, sizeof(kIndexMagic)) == 0) {
            for (int i = 0; i < kMax; ++i) {
                used_[i] = img.used[i] != 0;
                std::snprintf(names_[i], sizeof(names_[i]), "%s", img.names[i]);
                if (used_[i] && !valid_name(names_[i])) {
                    used_[i] = false;  // Corrupt entry: drop it
                    names_[i][0] = 0;
                }
            }
        }
        index_loaded_ = true;  // Missing/corrupt index = empty registry
    }
    bool all_done = true;
    for (int i = 0; i < kMax; ++i) {
        if (!used_[i] || loaded_[i]) {
            continue;
        }
        char path[32];
        path_for(i, path, sizeof(path));
        if (load_pcl2_list(storage, path, lists_[i])) {
            loaded_[i] = true;
        } else {
            all_done = false;  // Needs PSRAM, not up yet (D14) — retry
        }
    }
    return all_done;
}

}  // namespace math
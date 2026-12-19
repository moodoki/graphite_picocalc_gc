// list<N>.dat (N = 1..6, one file per list, perf fix 2026-07-22): delegates
// PCL2 encoding/decoding to the shared helper in list_io.cpp so ListStore and
// NamedLists stay identical on disk and in truncation handling.

#include <cstdio>

#include "platform/storage.hpp"
#include "math/list_io.hpp"
#include "math/lists.hpp"

namespace math {

namespace {

void path_for(int index, char* buf, size_t cap) {
    std::snprintf(buf, cap, "/picocalc/list%d.dat", index + 1);
}

}  // namespace

bool ListStore::save(platform::Storage& storage, int index) const {
    // Session state is authoritative even if the write fails (SD down): gate
    // out any pending cold-boot retry so it cannot clobber this edit.
    loaded_[index] = true;
    char path[24];
    path_for(index, path, sizeof(path));
    return save_pcl2_list(storage, path, lists_[index]);
}

bool ListStore::load(platform::Storage& storage) {
    bool all_done = true;
    for (int i = 0; i < kCount; ++i) {
        if (loaded_[i]) {
            continue;  // Already loaded — don't clobber an in-session edit
        }
        char path[24];
        path_for(i, path, sizeof(path));
        if (load_pcl2_list(storage, path, lists_[i])) {
            loaded_[i] = true;
        } else {
            all_done = false;
        }
    }
    return all_done;
}

}  // namespace math
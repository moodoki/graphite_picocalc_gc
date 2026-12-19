#pragma once

#include "math/array.hpp"

namespace platform {
class Storage;
}

namespace math {

// Shared PCL2 list file reader/writer used by both ListStore (list1..list6)
// and NamedLists (nlist0..nlist19). Uses platform::io_scratch() as its chunk
// buffer (callers must obey io_scratch.hpp's single-shot invariant).
//
// save_pcl2_list returns true when the full image was written.
// load_pcl2_list matches the store load contract: returns true when this list
// is done (loaded, missing, or corrupt/truncated — corrupt/truncated files
// clear `lst` instead of keeping partial data), and false only when the list
// needs PSRAM before PSRAM is initialized (D14) or resize fails.
bool save_pcl2_list(const platform::Storage& storage, const char* path, const Array& lst);
bool load_pcl2_list(const platform::Storage& storage, const char* path, Array& lst);

}  // namespace math
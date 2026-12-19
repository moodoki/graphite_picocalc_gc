#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>

#include "platform/io_scratch.hpp"
#include "platform/storage.hpp"
#include "graph/graph_state.hpp"
#include "math/lists.hpp"
#include "math/named_lists.hpp"

namespace graph {

namespace {

constexpr const char* kPath = "/picocalc/graphstate.dat";

// Bump when the GraphState layout changes ("PCG7", ...): old images
// then fail to load and callers fall back to defaults/migration.
// PCG3 (2026-07-18): + axis_labels. PCG4 (2026-07-19): + stat_plots.
// PCG5 (2026-07-20): + number (Phase 4C NumberMode).
// PCG6 (2026-07-26): + sequence mode (SeqFunctions, n range, style)
// and the reserved Batch 4 shading fields (one reset, not two — D38).
constexpr char kMagic[4] = {'P', 'C', 'G', '6'};

struct Image {
    char magic[4] = {};
    uint32_t size = 0;
    GraphState state;
};

static_assert(std::is_trivially_copyable_v<GraphState>, "raw image dump requires POD state");

// ~7.5 KB (7,496 B) — far too big for the stack; reused by save and load.
// D70 lever A: a view over the shared one-shot I/O region rather than
// its own static. Note this also moves it out of .data (GraphState has
// non-zero default member initialisers), so it costs no flash either.
static_assert(sizeof(Image) <= platform::kIoScratchBytes,
              "graph state image must fit the shared I/O scratch region");
Image& g_image = *reinterpret_cast<Image*>(platform::io_scratch());

bool validate_state(GraphState& s) {
    const auto mode_v = static_cast<int>(s.mode);
    const auto angle_v = static_cast<int>(s.angle);
    const auto disp_v = static_cast<int>(s.display);
    const auto num_v = static_cast<int>(s.number);
    if (mode_v < 0 || mode_v > static_cast<int>(Mode::kSeq) || angle_v < 0 ||
        angle_v > static_cast<int>(math::AngleMode::kDegrees) || disp_v < 0 ||
        disp_v > static_cast<int>(math::DisplayMode::kEng) || num_v < 0 ||
        num_v > static_cast<int>(math::NumberMode::kPolar)) {
        return false;
    }
    const auto& w = s.window;
    if (!std::isfinite(w.x_min) || !std::isfinite(w.x_max) || !(w.x_min < w.x_max) ||
        !std::isfinite(w.y_min) || !std::isfinite(w.y_max) || !(w.y_min < w.y_max) ||
        !std::isfinite(w.x_scl) || !(w.x_scl > 0) || !std::isfinite(w.y_scl) || !(w.y_scl > 0)) {
        return false;
    }
    if (!std::isfinite(s.t_step) || !(s.t_step > 0) || !std::isfinite(s.theta_step) ||
        !(s.theta_step > 0) || !std::isfinite(s.plot_step) || !(s.plot_step > 0)) {
        return false;
    }
    if (s.seq_style > 1) {
        s.seq_style = 0;
    }
    if (s.fix_digits < 0 || s.fix_digits > 9) {
        s.fix_digits = 2;
    }
    for (uint8_t& sm : s.shade_mode) {
        if (sm > 2) {
            sm = 0;
        }
    }
    constexpr int kMaxListRef = math::kNamedRefBase + math::NamedLists::kMax;
    for (StatPlotConfig& sp : s.stat_plots) {
        if (static_cast<int>(sp.type) >= kStatPlotTypeCount) {
            sp.type = StatPlotType::kScatter;
            sp.enabled = false;
        }
        if (sp.mark > 2) {
            sp.mark = 0;
        }
        if (sp.x_list >= kMaxListRef) {
            sp.x_list = 0;
        }
        if (sp.y_list >= kMaxListRef) {
            sp.y_list = 1;
        }
    }
    for (int i = 0; i < kFunctionSlots; ++i) {
        s.y.expr[i][config::kMaxExprLen - 1] = 0;
    }
    for (int i = 0; i < kParametricSlots; ++i) {
        s.param.x_expr[i][config::kMaxExprLen - 1] = 0;
        s.param.y_expr[i][config::kMaxExprLen - 1] = 0;
    }
    for (int i = 0; i < kPolarSlots; ++i) {
        s.polar.expr[i][config::kMaxExprLen - 1] = 0;
    }
    for (int i = 0; i < kSeqSlots; ++i) {
        s.seq.expr[i][config::kMaxExprLen - 1] = 0;
    }
    return true;
}

}  // namespace

bool GraphState::save(platform::Storage& storage) const {
    if (!storage.mounted()) {
        return false;
    }
    std::memcpy(g_image.magic, kMagic, sizeof(kMagic));
    g_image.size = sizeof(GraphState);
    g_image.state = *this;
    return storage.write_file(kPath, reinterpret_cast<const uint8_t*>(&g_image), sizeof(g_image));
}

bool GraphState::load(platform::Storage& storage) {
    if (!storage.mounted()) {
        return false;
    }
    const int n = storage.read_file(kPath, reinterpret_cast<uint8_t*>(&g_image), sizeof(g_image));
    if (n != static_cast<int>(sizeof(g_image)) ||
        std::memcmp(g_image.magic, kMagic, sizeof(kMagic)) != 0 ||
        g_image.size != sizeof(GraphState)) {
        return false;
    }
    if (!validate_state(g_image.state)) {
        return false;
    }
    *this = g_image.state;
    return true;
}

}  // namespace graph

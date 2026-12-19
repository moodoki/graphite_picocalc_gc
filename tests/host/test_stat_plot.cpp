// Host-side tests for graph::stat_plot validity helpers (issue #77).

#include <cstdio>

#include "graph/graph_state.hpp"
#include "graph/stat_plot.hpp"
#include "graph/viewport.hpp"
#include "math/lists.hpp"

namespace {

int g_failures = 0;
int g_checks = 0;

void check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        std::printf("FAIL: %s\n", what);
        ++g_failures;
    }
}

}  // namespace

int main() {
    graph::Viewport vp;
    vp.x_min = -10.0;
    vp.x_max = 10.0;
    vp.y_min = -10.0;
    vp.y_max = 10.0;
    vp.left = 0;
    vp.top = 16;
    vp.width = 320;
    vp.height = 284;

    // Reset all stat plots and lists.
    for (int i = 0; i < graph::kStatPlotSlots; ++i) {
        graph::state().stat_plots[i] = graph::StatPlotConfig{};
    }
    math::lists().list(0).clear();
    math::lists().list(1).clear();

    // 1. Disabled: neither enabled nor valid.
    graph::recompute_stat_plots(vp);
    check(!graph::any_stat_plot_enabled(), "disabled: not enabled");
    check(!graph::any_stat_plot_valid(), "disabled: not valid");

    // 2. Enabled with empty lists: enabled, NOT valid.
    auto& p0 = graph::state().stat_plots[0];
    p0.enabled = true;
    p0.type = graph::StatPlotType::kScatter;
    p0.x_list = 0;  // l1
    p0.y_list = 1;  // l2
    graph::recompute_stat_plots(vp);
    check(graph::any_stat_plot_enabled(), "empty lists: enabled");
    check(!graph::any_stat_plot_valid(), "empty lists: not valid");

    // 3. Enabled with populated l1/l2: enabled AND valid.
    math::Array& l1 = math::lists().list(0);
    math::Array& l2 = math::lists().list(1);
    check(l1.resize(3) && l2.resize(3), "resize l1/l2");
    for (int i = 0; i < 3; ++i) {
        l1.set(i, static_cast<math::calc_t>(i + 1));
        l2.set(i, static_cast<math::calc_t>((i + 1) * 2));
    }
    graph::recompute_stat_plots(vp);
    check(graph::any_stat_plot_enabled(), "populated lists: enabled");
    check(graph::any_stat_plot_valid(), "populated lists: valid");

    // 4. Disabled again after valid recompute: not valid.
    p0.enabled = false;
    check(!graph::any_stat_plot_enabled(), "re-disabled: not enabled");
    check(!graph::any_stat_plot_valid(), "re-disabled: not valid");

    std::printf("test_stat_plot: %d/%d passed\n", g_checks - g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}

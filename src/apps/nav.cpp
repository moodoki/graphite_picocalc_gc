#include "apps/nav.hpp"

#include "ui/screen_manager.hpp"
#include "math/lists.hpp"
#include "math/named_lists.hpp"
#include "apps/graph_screen.hpp"
#include "apps/mode_screen.hpp"
#include "apps/param_editor.hpp"
#include "apps/polar_editor.hpp"
#include "apps/seq_editor.hpp"
#include "apps/window_screen.hpp"
#include "apps/y_editor.hpp"
#include "graph/graph_state.hpp"

namespace apps {

const char* mode_editor_label() {
    switch (graph::state().mode) {
        case graph::Mode::kParametric:
            return "PAR";
        case graph::Mode::kPolar:
            return "R=";
        case graph::Mode::kSeq:
            return "u=";
        default:
            return "Y=";
    }
}

void push_mode_editor() {
    ui::Screen* target = &y_editor_screen();
    switch (graph::state().mode) {
        case graph::Mode::kParametric:
            target = &param_editor_screen();
            break;
        case graph::Mode::kPolar:
            target = &polar_editor_screen();
            break;
        case graph::Mode::kSeq:
            target = &seq_editor_screen();
            break;
        default:
            break;
    }
    ui::screen_manager().switch_to(target);
}

void goto_graph_trace() {
    graph_screen().start_trace();
    ui::screen_manager().switch_to(&graph_screen());
}

bool handle_global_fkeys(const platform::KeyEvent& ev) {
    using platform::Key;
    switch (ev.key) {
        case Key::kF1:
            push_mode_editor();
            return true;
        case Key::kF2:
            ui::screen_manager().switch_to(&window_screen());
            return true;
        case Key::kF3:
            ui::screen_manager().switch_to(&mode_screen());
            return true;
        case Key::kF4:
            goto_graph_trace();
            return true;
        case Key::kF5:
            ui::screen_manager().switch_to(&graph_screen());
            return true;
        default:
            return false;
    }
}

int cycle_list_ref(int ref, int dir) {
    const auto& nl = math::named_lists();
    const int fixed = math::ListStore::kCount;
    const int total = fixed + nl.count();
    int pos = ref;
    if (ref >= math::kNamedRefBase) {
        pos = fixed;  // Default to the first named position
        for (int n = 0; n < nl.count(); ++n) {
            if (nl.nth(n) == ref - math::kNamedRefBase) {
                pos = fixed + n;
                break;
            }
        }
    } else if (pos < 0 || pos >= fixed) {
        pos = 0;
    }
    pos = (pos + dir + total) % total;
    if (pos < fixed) {
        return pos;
    }
    return math::kNamedRefBase + nl.nth(pos - fixed);
}

}  // namespace apps

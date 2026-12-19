#pragma once

#include "platform/keyboard.hpp"

namespace apps {

// Shared navigation actions for the global F-key scheme (2026-07-18
// remap): every screen binds F1 to the mode-appropriate editor, F2 to
// window, F3 to mode, F4 to trace, and F5 to graph.

// Short F1 softkey label matching the current graph mode (Y=/PAR/R=/u=).
const char* mode_editor_label();

// F1: switch to the editor matching the current graph mode (Y=/PAR/R=/u=).
void push_mode_editor();

// F4 (from outside the graph screen): switch to the graph with trace
// active, TI-style.
void goto_graph_trace();

// Shared global F1..F5 handler using ScreenManager::switch_to() so repeated
// hops cannot leak stack slots up to kMaxDepth. Returns true if consumed.
bool handle_global_fkeys(const platform::KeyEvent& ev);

// Cycle a persisted list reference (0..5 = l1..l6, 6+k = named registry slot)
// by `dir` (+1/-1) across l1..l6 and currently used named lists.
int cycle_list_ref(int ref, int dir);

}  // namespace apps

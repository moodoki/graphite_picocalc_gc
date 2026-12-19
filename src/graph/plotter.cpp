#include "graph/plotter.hpp"

#include <cmath>
#include <cstdlib>

namespace graph {

void Plotter::begin() {
    pen_down_ = false;
}

void Plotter::point(gfx::Framebuffer& fb, int px, int py, bool defined, const PlotStyle& style) {
    if (!defined) {
        pen_down_ = false;
        return;
    }
    if (pen_down_ && std::abs(py - prev_py_) < kDiscontinuityThreshold) {
        fb.draw_line(prev_px_, prev_py_, px, py, style.color);
        if (style.thick) {
            fb.draw_line(prev_px_, prev_py_ + 1, px, py + 1, style.color);
        }
    } else {
        fb.set_pixel(px, py, style.color);
        if (style.thick) {
            fb.set_pixel(px, py + 1, style.color);
        }
    }
    prev_px_ = px;
    prev_py_ = py;
    pen_down_ = true;
}

}  // namespace graph

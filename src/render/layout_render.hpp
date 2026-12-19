#pragma once

#include "gfx/font.hpp"
#include "gfx/framebuffer.hpp"
#include "render/layout_node.hpp"

namespace render {

// Draw a layout tree with its top-left corner at (x, y).
void render_node(const LayoutNode* node, gfx::Framebuffer& fb, int x, int y, const gfx::Font& font,
                 platform::Color color);

}  // namespace render

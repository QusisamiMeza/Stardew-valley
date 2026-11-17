#include "tools/area_tool.h"

#include <algorithm>
#include <utility>

#include "ui/map_scene.h"

AreaTool::AreaTool(MapScene& scene): scene(scene) {}

void AreaTool::press(int row, int col, Qt::MouseButton button) {
    if (button == Qt::RightButton) {
        cancel();
        return;
    }
    if (button != Qt::LeftButton || selecting) {
        return;
    }

    selecting = true;
    start_row = end_row = row;
    start_col = end_col = col;
    update_preview();
}

void AreaTool::move(int row, int col, Qt::MouseButtons) {
    if (!selecting) {
        return;
    }
    end_row = row;
    end_col = col;
    update_preview();
}

void AreaTool::release(Qt::MouseButton button) {
    if (!selecting || button != Qt::LeftButton) {
        return;
    }

    const int top = std::min(start_row, end_row);
    const int left = std::min(start_col, end_col);
    const int bottom = std::max(start_row, end_row);
    const int right = std::max(start_col, end_col);
    cancel();

    for (int row = top; row <= bottom; ++row) {
        for (int col = left; col <= right; ++col) {
            apply(row, col);
        }
    }
}

void AreaTool::cancel() {
    if (selecting) {
        scene.hide_area_preview();
    }
    selecting = false;
}

void AreaTool::update_preview() {
    scene.show_area_preview(start_row, start_col, end_row, end_col, preview_color());
}

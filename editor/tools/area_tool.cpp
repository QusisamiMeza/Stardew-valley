#include "tools/area_tool.h"

#include <algorithm>

#include "ui/map_scene.h"

AreaTool::AreaTool(MapScene &scene): scene(scene) {}

void AreaTool::press(const MapCell &cell, Qt::MouseButton button) {
    if (button == Qt::RightButton) {
        cancel();
        return;
    }
    if (button != Qt::LeftButton || selecting) {
        return;
    }

    selecting = true;
    start = cell;
    end = cell;
    update_preview();
}

void AreaTool::move(const MapCell &cell, Qt::MouseButtons) {
    if (!selecting) {
        return;
    }
    end = cell;
    update_preview();
}

void AreaTool::release(Qt::MouseButton button) {
    if (!selecting || button != Qt::LeftButton) {
        return;
    }

    const int row1 = std::min(start.row, end.row);
    const int col1 = std::min(start.col, end.col);
    const int row2 = std::max(start.row, end.row);
    const int col2 = std::max(start.col, end.col);
    cancel();

    for (int row = row1; row <= row2; ++row) {
        for (int col = col1; col <= col2; ++col) {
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
    scene.show_area_preview(start.row, start.col, end.row, end.col, preview_color());
}

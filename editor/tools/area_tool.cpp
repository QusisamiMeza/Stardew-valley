#include "tools/area_tool.h"

#include <algorithm>
#include <utility>

#include "tools/map_painter.h"
#include "ui/map_scene.h"

AreaTool::AreaTool(MapScene& scene, MapPainter& painter): scene(scene), painter(painter) {}

void AreaTool::press(int row, int col, Qt::MouseButton button) {
    if (button == Qt::RightButton) {
        if (selecting) {
            cancel();
            return;
        }

        erasing = true;
        erase(row, col);
        return;
    }

    if (button != Qt::LeftButton || selecting || erasing) {
        return;
    }

    selecting = true;
    start_row = end_row = row;
    start_col = end_col = col;
    update_preview();
}

void AreaTool::move(int row, int col, Qt::MouseButtons buttons) {
    if (erasing && (buttons & Qt::RightButton)) {
        erase(row, col);
        return;
    }

    if (!selecting) {
        return;
    }

    end_row = row;
    end_col = col;
    update_preview();
}

void AreaTool::release(Qt::MouseButton button) {
    if (button == Qt::RightButton) {
        erasing = false;
        last_erased_row = -1;
        last_erased_col = -1;
        return;
    }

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

void AreaTool::erase(int row, int col) {
    if (row == last_erased_row && col == last_erased_col) {
        return;
    }

    painter.erase_cell(row, col);
    last_erased_row = row;
    last_erased_col = col;
}

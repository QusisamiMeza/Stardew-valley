#include "tools/brush_tool.h"

#include <utility>

#include "tools/map_painter.h"

BrushTool::BrushTool(MapPainter& painter): painter(painter) {}

void BrushTool::press(int row, int col, Qt::MouseButton button) { apply(row, col, button); }

void BrushTool::move(int row, int col, Qt::MouseButtons buttons) { apply(row, col, buttons); }

void BrushTool::release(Qt::MouseButton) {
    last_row = -1;
    last_col = -1;
}

void BrushTool::apply(int row, int col, Qt::MouseButtons buttons) {
    if (row == last_row && col == last_col) {
        return;
    }

    if (buttons & Qt::LeftButton) {
        painter.paint_cell(row, col);
    } else if (buttons & Qt::RightButton) {
        painter.erase_cell(row, col);
    } else {
        return;
    }

    last_row = row;
    last_col = col;
}

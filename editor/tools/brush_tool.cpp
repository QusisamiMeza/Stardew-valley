#include "tools/brush_tool.h"

#include "tools/map_painter.h"

BrushTool::BrushTool(MapPainter &painter): painter(painter) {}

void BrushTool::press(const MapCell &cell, Qt::MouseButton button) {
    apply(cell, button);
}

void BrushTool::move(const MapCell &cell, Qt::MouseButtons buttons) {
    apply(cell, buttons);
}

void BrushTool::release(Qt::MouseButton) {
    last_row = -1;
    last_col = -1;
}

void BrushTool::apply(const MapCell &cell, Qt::MouseButtons buttons) {
    if (cell.row == last_row && cell.col == last_col) {
        return;
    }

    if (buttons & Qt::LeftButton) {
        painter.paint_cell(cell.row, cell.col);
    } else if (buttons & Qt::RightButton) {
        painter.erase_cell(cell.row, cell.col);
    } else {
        return;
    }
    last_row = cell.row;
    last_col = cell.col;
}

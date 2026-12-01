#include "tools/eraser_tool.h"

#include "tools/map_painter.h"

EraserTool::EraserTool(MapScene& scene, MapPainter& painter):
        AreaTool(scene, painter), painter(painter) {}

void EraserTool::apply(int row, int col) { painter.clear_cell(row, col); }

QColor EraserTool::preview_color() const { return QColor(220, 50, 50, 80); }

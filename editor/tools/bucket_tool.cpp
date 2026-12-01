#include "tools/bucket_tool.h"

#include "tools/map_painter.h"

BucketTool::BucketTool(MapScene& scene, MapPainter& painter):
        AreaTool(scene, painter), painter(painter) {}

void BucketTool::apply(int row, int col) { painter.paint_cell(row, col); }

QColor BucketTool::preview_color() const { return QColor(50, 120, 220, 80); }

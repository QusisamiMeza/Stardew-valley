#ifndef ERASER_TOOL_H
#define ERASER_TOOL_H

#include "tools/area_tool.h"

class MapPainter;

class EraserTool : public AreaTool {
public:
    EraserTool(MapScene &scene, MapPainter &painter);

protected:
    void apply(int row, int col) override;
    QColor preview_color() const override;

private:
    MapPainter &painter;
};

#endif // ERASER_TOOL_H

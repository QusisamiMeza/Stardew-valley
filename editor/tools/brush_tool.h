#ifndef BRUSH_TOOL_H
#define BRUSH_TOOL_H

#include "tools/paint_tool.h"

class MapPainter;

class BrushTool: public PaintTool {
public:
    explicit BrushTool(MapPainter& painter);

    void press(int row, int col, Qt::MouseButton button) override;
    void move(int row, int col, Qt::MouseButtons buttons) override;
    void release(Qt::MouseButton button) override;

private:
    MapPainter& painter;
    int last_row = -1;
    int last_col = -1;

    void apply(int row, int col, Qt::MouseButtons buttons);
};

#endif  // BRUSH_TOOL_H

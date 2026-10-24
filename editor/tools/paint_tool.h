#ifndef PAINT_TOOL_H
#define PAINT_TOOL_H

#include <Qt>

struct MapCell {
    int row;
    int col;
};

class PaintTool {
public:
    virtual void press(const MapCell &cell, Qt::MouseButton button) = 0;
    virtual void move(const MapCell &cell, Qt::MouseButtons buttons) = 0;
    virtual void release(Qt::MouseButton button) = 0;

    virtual ~PaintTool() = default;
};

#endif // PAINT_TOOL_H

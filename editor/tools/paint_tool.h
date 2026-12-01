#ifndef PAINT_TOOL_H
#define PAINT_TOOL_H

#include <Qt>

class PaintTool {
public:
    virtual void press(int row, int col, Qt::MouseButton button) = 0;
    virtual void move(int row, int col, Qt::MouseButtons buttons) = 0;
    virtual void release(Qt::MouseButton button) = 0;

    virtual void activate() {}
    virtual bool deactivate() { return true; }

    virtual ~PaintTool() = default;
};

#endif  // PAINT_TOOL_H

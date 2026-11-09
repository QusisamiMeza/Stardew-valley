#ifndef ENTITY_TOOL_H
#define ENTITY_TOOL_H

#include "tools/paint_tool.h"

class EntityPlacer;

class EntityTool: public PaintTool {
public:
    explicit EntityTool(EntityPlacer& placer);

    void press(int row, int col, Qt::MouseButton button) override;
    void move(int row, int col, Qt::MouseButtons buttons) override;
    void release(Qt::MouseButton button) override;

private:
    EntityPlacer& placer;
};

#endif  // ENTITY_TOOL_H

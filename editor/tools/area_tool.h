#ifndef AREA_TOOL_H
#define AREA_TOOL_H

#include <QColor>

#include "tools/paint_tool.h"

class MapScene;

class AreaTool: public PaintTool {
public:
    explicit AreaTool(MapScene& scene);

    void press(int row, int col, Qt::MouseButton button) override;
    void move(int row, int col, Qt::MouseButtons buttons) override;
    void release(Qt::MouseButton button) override;

protected:
    virtual void apply(int row, int col) = 0;
    virtual QColor preview_color() const = 0;

private:
    MapScene& scene;
    bool selecting = false;
    int start_row = 0;
    int start_col = 0;
    int end_row = 0;
    int end_col = 0;

    void update_preview();
    void cancel();
};

#endif  // AREA_TOOL_H

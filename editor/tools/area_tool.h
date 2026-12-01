#ifndef AREA_TOOL_H
#define AREA_TOOL_H

#include <QColor>
#include <utility>

#include "tools/paint_tool.h"

class MapPainter;
class MapScene;

class AreaTool: public PaintTool {
public:
    AreaTool(MapScene& scene, MapPainter& painter);

    void press(int row, int col, Qt::MouseButton button) override;
    void move(int row, int col, Qt::MouseButtons buttons) override;
    void release(Qt::MouseButton button) override;

protected:
    virtual void apply(int row, int col) = 0;
    virtual QColor preview_color() const = 0;

private:
    MapScene& scene;
    MapPainter& painter;
    bool selecting = false;
    int start_row = 0;
    int start_col = 0;
    int end_row = 0;
    int end_col = 0;

    bool erasing = false;
    int last_erased_row = -1;
    int last_erased_col = -1;

    void update_preview();
    void cancel();
    void erase(int row, int col);
};

#endif  // AREA_TOOL_H

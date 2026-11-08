#ifndef BUCKET_TOOL_H
#define BUCKET_TOOL_H

#include "tools/area_tool.h"

class MapPainter;

class BucketTool: public AreaTool {
public:
    BucketTool(MapScene& scene, MapPainter& painter);

protected:
    void apply(int row, int col) override;
    QColor preview_color() const override;

private:
    MapPainter& painter;
};

#endif  // BUCKET_TOOL_H

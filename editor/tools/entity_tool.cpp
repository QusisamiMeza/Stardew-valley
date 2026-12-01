#include "tools/entity_tool.h"

#include "tools/entity_placer.h"

EntityTool::EntityTool(EntityPlacer& placer): placer(placer) {}

void EntityTool::press(int row, int col, Qt::MouseButton button) {
    if (button == Qt::LeftButton) {
        placer.place_entity(row, col);
    } else if (button == Qt::RightButton) {
        placer.remove_entity(row, col);
    }
}

void EntityTool::move(int, int, Qt::MouseButtons) {}

void EntityTool::release(Qt::MouseButton) {}

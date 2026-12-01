#include "tools/tool_selector.h"

#include <utility>

void ToolSelector::add(int id, std::unique_ptr<PaintTool> tool) { tools[id] = std::move(tool); }

void ToolSelector::select(int id) {
    if (active == id) {
        return;
    }
    if (active && !active_tool().deactivate()) {
        return;
    }

    active = id;
    active_tool().activate();
}

int ToolSelector::active_id() const { return active.value(); }

void ToolSelector::press(int row, int col, Qt::MouseButton button) {
    active_tool().press(row, col, button);
}

void ToolSelector::move(int row, int col, Qt::MouseButtons buttons) {
    active_tool().move(row, col, buttons);
}

void ToolSelector::release(Qt::MouseButton button) { active_tool().release(button); }

PaintTool& ToolSelector::active_tool() { return *tools.at(active.value()); }

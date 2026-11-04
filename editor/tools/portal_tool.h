#ifndef PORTAL_TOOL_H
#define PORTAL_TOOL_H

#include <cstdint>

#include "tools/paint_tool.h"

class PortalCreator;

class PortalTool : public PaintTool {
public:
    explicit PortalTool(PortalCreator &painter);

    void press(int row, int col, Qt::MouseButton button) override;
    void move(int row, int col, Qt::MouseButtons buttons) override;
    void release(Qt::MouseButton button) override;

    void activate() override;
    bool deactivate() override;

private:
    enum class State {
        WAITING_ORIGIN,
        WAITING_DESTINATION
    };

    PortalCreator &painter;
    State state = State::WAITING_ORIGIN;
    uint16_t origin_zone = 0;
    int origin_row = 0;
    int origin_col = 0;

    void select_origin(int row, int col);
    void finish_portal_creation(int row, int col);
    void reset();
};

#endif // PORTAL_TOOL_H

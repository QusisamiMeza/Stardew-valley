#include "tools/portal_tool.h"

#include "tools/portal_creator.h"

PortalTool::PortalTool(PortalCreator& painter): painter(painter) {}

void PortalTool::press(int row, int col, Qt::MouseButton button) {
    if (button != Qt::LeftButton) {
        return;
    }

    if (state == State::WAITING_ORIGIN) {
        select_origin(row, col);
    } else {
        finish_portal_creation(row, col);
    }
}

void PortalTool::move(int, int, Qt::MouseButtons) {}

void PortalTool::release(Qt::MouseButton) {}

void PortalTool::activate() {
    reset();
    painter.show_message("Crear Portal", "Seleccioná la celda de origen del portal.");
}

bool PortalTool::deactivate() {
    if (state == State::WAITING_ORIGIN) {
        return true;
    }
    if (!painter.confirm_cancel_portal()) {
        return false;
    }

    reset();
    return true;
}

void PortalTool::select_origin(int row, int col) {
    if (!painter.is_walkable(row, col) || painter.has_portal(row, col)) {
        painter.show_warning("Error",
                             "No se puede colocar un portal sobre un objeto o sobre otro portal.");
        painter.end_portal_creation();
        return;
    }

    const std::optional<uint16_t> destination = painter.ask_destination_zone();
    if (!destination) {
        painter.end_portal_creation();
        return;
    }

    origin_zone = painter.selected_zone_id();
    origin_row = row;
    origin_col = col;
    state = State::WAITING_DESTINATION;

    painter.show_zone(*destination);
    painter.show_message("Crear Portal", "Seleccioná la celda de destino del portal.");
}

void PortalTool::finish_portal_creation(int row, int col) {
    if (!painter.is_walkable(row, col)) {
        painter.show_warning("Error", "El destino del portal tiene que ser una celda transitable.");
        return;
    }

    painter.add_portal(origin_zone, origin_row, origin_col, row, col);
    painter.show_zone(origin_zone);
    reset();

    painter.show_message("Portal creado", "Portal creado Exitosamente!");
    painter.end_portal_creation();
}

void PortalTool::reset() {
    state = State::WAITING_ORIGIN;
    origin_zone = 0;
    origin_row = 0;
    origin_col = 0;
}

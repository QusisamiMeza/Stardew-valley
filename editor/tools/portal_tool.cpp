#include "tools/portal_tool.h"

#include "tools/portal_creator.h"

PortalTool::PortalTool(PortalCreator& creator): creator(creator) {}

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
    creator.show_message("Crear Portal", "Seleccioná la celda de origen del portal.");
}

bool PortalTool::deactivate() {
    if (state == State::WAITING_ORIGIN) {
        return true;
    }
    if (!creator.confirm_cancel_portal()) {
        return false;
    }

    reset();
    return true;
}

void PortalTool::select_origin(int row, int col) {
    const bool valid_cell = creator.is_walkable(row, col) || creator.is_object_base(row, col);
    if (!valid_cell || creator.has_portal(row, col)) {
        creator.show_warning("Error",
                             "El portal tiene que ir en una celda transitable o en la base de un "
                             "objeto.");
        creator.end_portal_creation();
        return;
    }

    const std::optional<uint16_t> destination = creator.ask_destination_zone();
    if (!destination) {
        creator.end_portal_creation();
        return;
    }

    origin_zone = creator.selected_zone_id();
    origin_row = row;
    origin_col = col;
    state = State::WAITING_DESTINATION;
    creator.lock_zone_selection();

    creator.show_zone(*destination);
    creator.show_message("Crear Portal", "Seleccioná la celda de destino del portal.");
}

void PortalTool::finish_portal_creation(int row, int col) {
    if (!creator.is_walkable(row, col)) {
        creator.show_warning("Error", "El destino del portal tiene que ser una celda transitable.");
        return;
    }

    creator.add_portal(origin_zone, origin_row, origin_col, row, col);
    creator.show_zone(origin_zone);
    reset();

    creator.show_message("Portal creado", "Portal creado Exitosamente!");
    creator.end_portal_creation();
}

void PortalTool::reset() {
    creator.unlock_zone_selection();
    state = State::WAITING_ORIGIN;
    origin_zone = 0;
    origin_row = 0;
    origin_col = 0;
}

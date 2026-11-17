#include "tools/portal_creator.h"

#include <vector>

#include "model/map_editor.h"
#include "ui/editor_dialogs.h"

PortalCreator::PortalCreator(MapEditor& editor, const EditorDialogs& dialogs, QObject* parent):
        QObject(parent), editor(editor), dialogs(dialogs) {}

uint16_t PortalCreator::selected_zone_id() const { return editor.current_zone_id(); }

std::optional<uint16_t> PortalCreator::ask_destination_zone() {
    std::vector<const Zone*> destinations;
    for (const Zone& zone: editor.map().zones()) {
        if (is_selectable_portal_destination(zone)) {
            destinations.push_back(&zone);
        }
    }

    return dialogs.choose_zone(destinations);
}

void PortalCreator::show_zone(uint16_t zone_id) { emit zone_requested(zone_id); }

bool PortalCreator::is_walkable(int row, int col) const { return editor.is_walkable(row, col); }

bool PortalCreator::is_object_base(int row, int col) const {
    return editor.is_object_base(row, col);
}

bool PortalCreator::has_portal(int row, int col) const { return editor.has_portal(row, col); }

void PortalCreator::add_portal(uint16_t origin_zone, int origin_row, int origin_col, int row,
                              int col) {
    EntitySpawn portal;
    portal.kind = EntityKind::PORTAL;
    portal.x = origin_col + 0.5f;
    portal.y = origin_row + 0.5f;
    portal.target_zone = editor.current_zone_id();
    portal.target_x = col + 0.5f;
    portal.target_y = row + 0.5f;
    editor.map().find_zone(origin_zone)->add_entity(portal);
}

void PortalCreator::end_portal_creation() { emit creation_ended(); }

bool PortalCreator::confirm_cancel_portal() { return dialogs.confirm_cancel_portal(); }

void PortalCreator::show_message(const QString& title, const QString& text) {
    dialogs.show_message(title, text);
}

void PortalCreator::show_warning(const QString& title, const QString& text) {
    dialogs.show_warning(title, text);
}

bool PortalCreator::is_selectable_portal_destination(const Zone& zone) const {
    const Zone& origin = editor.current_zone();
    const bool inside_dungeon =
            origin.type() == ZoneType::DUNGEON && zone.type() == ZoneType::DUNGEON;
            
    return zone.id() != editor.current_zone_id() && origin.can_connect_to(zone) && !inside_dungeon;
}

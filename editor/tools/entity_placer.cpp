#include "tools/entity_placer.h"

#include <string>

#include "model/map_editor.h"
#include "ui/editor_dialogs.h"

EntityPlacer::EntityPlacer(MapEditor& editor, const EditorDialogs& dialogs):
        editor(editor), dialogs(dialogs) {}

void EntityPlacer::place_entity(int row, int col) {
    if (!editor.selected_asset() || !editor.selected_asset()->info.entity) {
        return;
    }
    const MapEditor::SelectedAsset& asset = *editor.selected_asset();

    if (asset.info.entity->kind == EntityKind::PORTAL) {
        place_dungeon_portal(row, col);
        return;
    }

    if (asset.info.entity->kind == EntityKind::TRAP) {
        place_trap(row, col);
        return;
    }

    place_on_free_cell(row, col);
}

void EntityPlacer::place_on_free_cell(int row, int col) {
    if (!editor.is_walkable(row, col) || is_occupied(row, col)) {
        dialogs.show_warning("Entidad",
                             "Tiene que ir en una celda transitable y sin otra entidad.");
        return;
    }

    add_selected_entity(row, col);
}

void EntityPlacer::place_trap(int row, int col) {
    if (!editor.can_place_traps()) {
        dialogs.show_warning("Trampa",
                             "Las trampas solo van en los niveles 1 a 10 de la mazmorra.");
        return;
    }

    const std::string label = editor.selected_asset()->info.entity->label.toStdString();
    if (label == TRAP_SPIKES_LABEL) {
        place_spikes(row, col);
    } else if (is_flamethrower_label(label)) {
        place_flamethrower(row, col, label);
    }
}

void EntityPlacer::place_spikes(int row, int col) {
    if (!editor.is_walkable(row, col) || is_occupied(row, col) ||
        editor.trap_rules().is_reserved(col, row)) {
        dialogs.show_warning("Trampa", "Los pinches tienen que ir en una celda transitable y sin "
                                       "otra entidad, que no sea la llegada de un portal ni el "
                                       "acceso al nivel siguiente.");
        return;
    }

    add_selected_entity(row, col);
}

void EntityPlacer::place_flamethrower(int row, int col, const std::string& label) {
    if (!editor.has_wall(row, col) || is_occupied(row, col)) {
        dialogs.show_warning("Trampa", "El lanzallamas tiene que ir sobre una pared, sin otra "
                                       "entidad.");
        return;
    }

    const TrapRules rules = editor.trap_rules();
    const auto flame = rules.flame_target(col, row, label);
    if (!flame || !rules.is_valid_flame_target(flame->first, flame->second)) {
        dialogs.show_warning("Trampa", "El lanzallamas no puede disparar hacia ese lado: la celda "
                                       "tiene que ser transitable y libre, y no puede ser la "
                                       "llegada de un portal ni el acceso al siguiente nivel.");
        return;
    }

    add_selected_entity(row, col);
}

bool EntityPlacer::is_occupied(int row, int col) const {
    return editor.has_portal(row, col) || editor.has_player_spawn(row, col) ||
           (editor.has_entity(row, col) && !editor.has_enemy_spawn(row, col));
}

void EntityPlacer::add_selected_entity(int row, int col) {
    const MapEditor::SelectedAsset& asset = *editor.selected_asset();
    EntitySpawn entity;
    entity.kind = asset.info.entity->kind;
    entity.x = col + 0.5f;
    entity.y = row + 0.5f;
    entity.asset_path = asset.id.toStdString();
    entity.label = asset.info.entity->label.toStdString();

    editor.add_entity(entity);
    editor.remove_enemy_spawn(row, col);
}

void EntityPlacer::remove_entity(int row, int col) {
    if (editor.has_portal(row, col)) {
        editor.remove_portal(row, col);
    } else {
        editor.remove_entity(row, col);
    }
}

void EntityPlacer::clear_cell(int row, int col) {
    editor.remove_portal(row, col);
    editor.remove_entity(row, col);
}

void EntityPlacer::place_dungeon_portal(int row, int col) {
    if ((!editor.is_walkable(row, col) && !editor.is_object_base(row, col)) ||
        editor.has_portal(row, col)) {
        dialogs.show_warning("Portal", "El portal tiene que ir en una celda transitable o en la "
                                       "base de un objeto, sin otro portal.");
        return;
    }

    const MapEditor::SelectedAsset& asset = *editor.selected_asset();
    try {
        editor.place_dungeon_portal(row, col, asset.info.entity->label.toStdString(),
                                    asset.id.toStdString());
        editor.remove_enemy_spawn(row, col);
    } catch (const DungeonEditError& error) {
        dialogs.show_warning("Portal", error.what());
    }
}

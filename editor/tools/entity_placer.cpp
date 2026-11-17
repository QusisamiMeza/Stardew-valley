#include "tools/entity_placer.h"

#include "model/map_editor.h"
#include "ui/editor_dialogs.h"
#include "ui/map_scene.h"
#include "ui/zone_view.h"

EntityPlacer::EntityPlacer(MapEditor& editor, MapScene& scene, ZoneView& view,
                           const EditorDialogs& dialogs):
        editor(editor), scene(scene), view(view), dialogs(dialogs) {}

void EntityPlacer::place_entity(int row, int col) {
    if (!editor.selected_asset() || !editor.selected_asset()->info.entity) {
        return;
    }
    const MapEditor::SelectedAsset& asset = *editor.selected_asset();

    if (asset.info.entity->kind == EntityKind::PORTAL) {
        place_dungeon_portal(row, col);
        return;
    }

    EntitySpawn entity;
    entity.kind = asset.info.entity->kind;
    entity.x = col + 0.5f;
    entity.y = row + 0.5f;
    entity.asset_path = asset.id.toStdString();
    entity.label = asset.info.entity->label.toStdString();

    editor.current_zone().add_entity(entity);
    scene.set_entity(row, col, asset.pixmap, asset.info.entity->label);
}

void EntityPlacer::remove_entity(int row, int col) {
    if (editor.has_portal(row, col)) {
        remove_portal(row, col);
        return;
    }

    const EntitySpawn* entity = editor.entity_at(row, col);
    if (!entity) {
        return;
    }

    editor.current_zone().remove_entity_at(entity->kind, uint16_t(col), uint16_t(row));
    scene.clear_entity(row, col);
}

void EntityPlacer::clear_cell(int row, int col) {
    remove_portal(row, col);
    remove_entity(row, col);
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
        editor.dungeon_editor().place_portal(editor.current_zone(), row, col,
                                             asset.info.entity->label.toStdString(),
                                             asset.id.toStdString());
    } catch (const DungeonEditError& error) {
        dialogs.show_warning("Portal", error.what());
        return;
    }

    view.show();
}

void EntityPlacer::remove_portal(int row, int col) {
    if (editor.current_zone().remove_entity_at(EntityKind::PORTAL, uint16_t(col),
                                               uint16_t(row))) {
        scene.clear_portal(row, col);
    }
}

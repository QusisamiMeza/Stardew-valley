#include "ui/zone_view.h"

#include <cmath>

#include "model/map_editor.h"
#include "ui/assets_set.h"
#include "ui/map_scene.h"
#include "ui/zone_names.h"

ZoneView::ZoneView(MapScene& scene, const AssetsSet& assets, const MapEditor& editor):
        scene(scene), assets(assets), editor(editor) {}

void ZoneView::show_current_zone() {
    const Zone& zone = editor.current_zone();
    scene.clear_tiles();
    scene.clear_portals();
    scene.clear_entities();
    scene.clear_enemy_spawns();
    scene.clear_player_spawns();
    scene.clear_flames();
    scene.resize(zone.height(), zone.width());

    draw_tiles(zone);
    draw_portals(zone);
    draw_entities(zone);
}

void ZoneView::draw_tiles(const Zone& zone) {
    for (int row = 0; row < zone.height(); ++row) {
        for (int col = 0; col < zone.width(); ++col) {
            for (TileLayer layer: {TileLayer::BACKGROUND, TileLayer::WALL, TileLayer::DECORATION,
                                   TileLayer::FOREGROUND}) {
                update_cell(zone, row, col, layer);
            }
        }
    }
}

void ZoneView::update_tile(int row, int col, TileLayer layer) {
    update_cell(editor.current_zone(), row, col, layer);
}

void ZoneView::update_entity(int row, int col) {
    scene.clear_entity(row, col);
    scene.clear_enemy_spawn(row, col);
    scene.clear_player_spawn(row, col);
    scene.clear_flame(row, col);
    for (const EntitySpawn& entity: editor.current_zone().entities()) {
        if (entity.kind != EntityKind::PORTAL && is_at(entity, row, col)) {
            draw_entity(entity);
        }
    }
}

void ZoneView::update_portal(int row, int col) {
    scene.clear_portal(row, col);
    for (const EntitySpawn& entity: editor.current_zone().entities()) {
        if (entity.kind == EntityKind::PORTAL && is_at(entity, row, col)) {
            draw_portal(entity);
        }
    }
}

void ZoneView::update_cell(const Zone& zone, int row, int col, TileLayer layer) {
    const uint16_t x = uint16_t(col);
    const uint16_t y = uint16_t(row);
    if (!zone.has_tile_at(x, y, layer)) {
        scene.clear_tile(row, col, layer);
        return;
    }

    const Tile& tile = zone.tile_at(x, y, layer);
    const auto asset = assets.find_asset(QString::fromStdString(tile.asset_path));
    if (!asset) {
        scene.clear_tile(row, col, layer);
        return;
    }

    scene.set_tile(row, col, layer, asset->pixmap, tile.footprint_w, tile.footprint_h);
}

void ZoneView::draw_portals(const Zone& zone) {
    for (const EntitySpawn& entity: zone.entities()) {
        if (entity.kind == EntityKind::PORTAL) {
            draw_portal(entity);
        }
    }
}

void ZoneView::draw_portal(const EntitySpawn& portal) {
    const Zone* target = editor.map().find_zone(portal.target_zone);
    const QString tooltip = QString("→ %1 (%2, %3)")
                                    .arg(target ? zone_name(*target) : "zona inexistente")
                                    .arg(int(std::floor(portal.target_x)))
                                    .arg(int(std::floor(portal.target_y)));

    const int row = int(std::floor(portal.y));
    const int col = int(std::floor(portal.x));
    const auto asset = assets.find_asset(QString::fromStdString(portal.asset_path));

    if (asset) {
        scene.set_portal(row, col, asset->pixmap, tooltip);
    } else {
        scene.set_portal(row, col, tooltip);
    }
}

void ZoneView::draw_entities(const Zone& zone) {
    for (const EntitySpawn& entity: zone.entities()) {
        if (entity.kind != EntityKind::PORTAL) {
            draw_entity(entity);
        }
    }
}

void ZoneView::draw_entity(const EntitySpawn& entity) {
    if (is_enemy_spawn(entity)) {
        scene.set_enemy_spawn(int(std::floor(entity.y)), int(std::floor(entity.x)));
        return;
    }

    if (is_player_spawn(entity)) {
        scene.set_player_spawn(int(std::floor(entity.y)), int(std::floor(entity.x)));
        return;
    }

    const auto asset = assets.find_asset(QString::fromStdString(entity.asset_path));
    if (asset) {
        scene.set_entity(int(std::floor(entity.y)), int(std::floor(entity.x)), asset->pixmap,
                         QString::fromStdString(entity.label));
    }

    draw_flame(entity);
}

void ZoneView::draw_flame(const EntitySpawn& trap) {
    const int row = int(std::floor(trap.y));
    const int col = int(std::floor(trap.x));
    const auto flame = editor.trap_rules().flame_target(col, row, trap.label);

    if (flame && editor.current_zone().in_bounds(uint16_t(flame->first), uint16_t(flame->second))) {
        scene.set_flame(row, col, flame->second, flame->first);
    }
}

bool ZoneView::is_enemy_spawn(const EntitySpawn& entity) const {
    return entity.kind == EntityKind::SPAWN_POINT && entity.label == ENEMY_SPAWN_LABEL;
}

bool ZoneView::is_player_spawn(const EntitySpawn& entity) const {
    return entity.kind == EntityKind::SPAWN_POINT && entity.label == PLAYER_SPAWN_LABEL;
}

bool ZoneView::is_at(const EntitySpawn& entity, int row, int col) const {
    return int(std::floor(entity.y)) == row && int(std::floor(entity.x)) == col;
}

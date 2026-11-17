#include "ui/zone_view.h"

#include <cmath>

#include "model/map_editor.h"
#include "ui/assets_set.h"
#include "ui/map_scene.h"
#include "ui/zone_names.h"

ZoneView::ZoneView(MapScene& scene, const AssetsSet& assets, const MapEditor& editor):
        scene(scene), assets(assets), editor(editor) {}

void ZoneView::show_actual_zone() {
    const Zone& zone = editor.current_zone();
    scene.clear_tiles();
    scene.clear_portals();
    scene.clear_entities();
    scene.resize(zone.height(), zone.width());

    draw_tiles(zone);
    draw_portals(zone);
    draw_entities(zone);
}

void ZoneView::draw_tiles(const Zone& zone) {
    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            for (TileLayer layer: {TileLayer::BACKGROUND, TileLayer::FOREGROUND}) {
                if (!zone.has_tile_at(x, y, layer)) {
                    continue;
                }

                const Tile& tile = zone.tile_at(x, y, layer);
                const auto asset = assets.find_asset(QString::fromStdString(tile.asset_path));
                if (asset) {
                    scene.set_tile(y, x, layer, asset->pixmap, tile.footprint_w,
                                   tile.footprint_h);
                }
            }
        }
    }
}

void ZoneView::draw_portals(const Zone& zone) {
    for (const EntitySpawn& entity: zone.entities()) {
        if (entity.kind != EntityKind::PORTAL) {
            continue;
        }

        const Zone* target = editor.map().find_zone(entity.target_zone);
        const QString tooltip = QString("→ %1 (%2, %3)")
                                        .arg(target ? zone_name(*target) : "zona inexistente")
                                        .arg(int(std::floor(entity.target_x)))
                                        .arg(int(std::floor(entity.target_y)));
        
        const int row = int(std::floor(entity.y));
        const int col = int(std::floor(entity.x));
        const auto asset = assets.find_asset(QString::fromStdString(entity.asset_path));
        
        if (asset) {
            scene.set_portal(row, col, asset->pixmap, tooltip);
        } else {
            scene.set_portal(row, col, tooltip);
        }
    }
}

void ZoneView::draw_entities(const Zone& zone) {
    for (const EntitySpawn& entity: zone.entities()) {
        if (entity.kind == EntityKind::PORTAL) {
            continue;
        }

        const auto asset = assets.find_asset(QString::fromStdString(entity.asset_path));
        if (asset) {
            scene.set_entity(int(std::floor(entity.y)), int(std::floor(entity.x)), asset->pixmap,
                             QString::fromStdString(entity.label));
        }
    }
}

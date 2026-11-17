#include "tools/map_painter.h"

#include <algorithm>

#include "model/map_editor.h"
#include "tools/entity_placer.h"

const uint16_t DEFAULT_GROUND_INDEX = 0;
const uint8_t MAX_FULL_COLLISION_HEIGHT = 5;

MapPainter::MapPainter(MapEditor& editor, MapScene& scene, EntityPlacer& entities):
        editor(editor), scene(scene), entities(entities) {}

void MapPainter::paint_cell(int row, int col) {
    if (!editor.selected_asset()) {
        return;
    }

    const MapEditor::SelectedAsset& asset = *editor.selected_asset();
    const AssetInfo& info = asset.info;
    Tile def;
    def.id = asset.id.toStdString();
    def.layer = info.layer;
    def.is_solid = info.collision != Collision::NONE;
    def.asset_path = def.id;

    if (def.layer == TileLayer::FOREGROUND) {
        const bool cell = info.collision == Collision::CELL;
        def.footprint_w = cell ? 1 : footprint_cells(asset.pixmap.width());
        def.footprint_h = info.collision == Collision::FULL ?
                                  std::min(footprint_cells(asset.pixmap.height()),
                                           MAX_FULL_COLLISION_HEIGHT) :
                                  1;

        row -= def.footprint_h - 1;
        col -= (def.footprint_w - 1) / 2;

        if (!is_object_in_bounds(row, col, def.footprint_w, def.footprint_h)) {
            return;
        }
    }

    const uint16_t index = editor.map().add_tile(def);
    editor.current_zone().set_tile(uint16_t(col), uint16_t(row), def.layer, index);
    scene.set_tile(row, col, info.layer, asset.pixmap, def.footprint_w, def.footprint_h);
}

void MapPainter::erase_cell(int row, int col) {
    if (editor.has_portal(row, col) || editor.entity_at(row, col)) {
        entities.remove_entity(row, col);
        return;
    }

    Zone& zone = editor.current_zone();
    const uint16_t x = uint16_t(col);
    const uint16_t y = uint16_t(row);

    if (const std::optional<GridCell> anchor = find_object_at(row, col)) {
        zone.clear_tile(uint16_t(anchor->col), uint16_t(anchor->row), TileLayer::FOREGROUND);
        scene.clear_tile(anchor->row, anchor->col, TileLayer::FOREGROUND);

    } else if (zone.tile_index_at(x, y, TileLayer::BACKGROUND) != DEFAULT_GROUND_INDEX) {
        zone.set_tile(x, y, TileLayer::BACKGROUND, DEFAULT_GROUND_INDEX);
        scene.clear_tile(row, col, TileLayer::BACKGROUND);
    }
}

void MapPainter::clear_cell(int row, int col) {
    entities.clear_cell(row, col);

    Zone& zone = editor.current_zone();
    const uint16_t x = uint16_t(col);
    const uint16_t y = uint16_t(row);

    if (const std::optional<GridCell> anchor = find_object_at(row, col)) {
        zone.clear_tile(uint16_t(anchor->col), uint16_t(anchor->row), TileLayer::FOREGROUND);
        scene.clear_tile(anchor->row, anchor->col, TileLayer::FOREGROUND);
    }
    zone.set_tile(x, y, TileLayer::BACKGROUND, DEFAULT_GROUND_INDEX);
    scene.clear_tile(row, col, TileLayer::BACKGROUND);
}

bool MapPainter::is_object_in_bounds(int row, int col, uint8_t footprint_w,
                                     uint8_t footprint_h) const {
    const Zone& zone = editor.current_zone();
    if (row < 0 || col < 0 || col + footprint_w > zone.width() ||
        row + footprint_h > zone.height()) {
        return false;
    }

    for (int y = row; y < row + footprint_h; ++y) {
        for (int x = col; x < col + footprint_w; ++x) {
            uint16_t anchor_x = 0;
            uint16_t anchor_y = 0;
            if (zone.object_covers(uint16_t(x), uint16_t(y), anchor_x, anchor_y) &&
                (anchor_x != col || anchor_y != row)) {
                return false;
            }
        }
    }

    return true;
}

std::optional<GridCell> MapPainter::find_object_at(int row, int col) const {
    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;
    if (editor.current_zone().object_covers(uint16_t(col), uint16_t(row), anchor_x, anchor_y)) {
        return GridCell{anchor_y, anchor_x};
    }
    return scene.object_anchor_at(row, col);
}

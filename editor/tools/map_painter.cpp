#include "tools/map_painter.h"

#include <algorithm>

#include "model/map_editor.h"
#include "tools/entity_placer.h"

const uint8_t MAX_FULL_COLLISION_HEIGHT = 5;

MapPainter::MapPainter(MapEditor& editor, const MapScene& scene, EntityPlacer& entities):
        editor(editor), scene(scene), entities(entities) {}

void MapPainter::paint_cell(int row, int col) {
    if (!editor.selected_asset()) {
        return;
    }

    const MapEditor::SelectedAsset& asset = *editor.selected_asset();
    const AssetInfo& info = asset.info;
    Tile tile;
    tile.id = asset.id.toStdString();
    tile.layer = info.layer;
    tile.is_solid = info.collision != Collision::NONE;
    tile.asset_path = tile.id;

    if (tile.layer == TileLayer::DECORATION || tile.layer == TileLayer::FOREGROUND) {
        const bool cell_collision = info.collision == Collision::CELL;
        tile.footprint_w = cell_collision ? 1 : footprint_cells(asset.pixmap.width());
        const int sprite_rows = footprint_cells(asset.pixmap.height());
        tile.footprint_h =
                info.collision == Collision::FULL ?
                        uint8_t(std::clamp(sprite_rows - 1, 1, int(MAX_FULL_COLLISION_HEIGHT))) :
                        1;

        row -= tile.footprint_h - 1;
        col -= (tile.footprint_w - 1) / 2;

        if (!is_object_in_bounds(row, col, tile.footprint_w, tile.footprint_h)) {
            return;
        }

        if (tile.layer == TileLayer::FOREGROUND &&
            overlaps_other_object(row, col, tile.footprint_w, tile.footprint_h)) {
            return;
        }
    }

    editor.place_tile(row, col, tile);
}

void MapPainter::erase_cell(int row, int col) {
    if (editor.has_portal(row, col) || editor.has_entity(row, col)) {
        entities.remove_entity(row, col);
        return;
    }

    if (const std::optional<GridCell> anchor = find_object_at(row, col)) {
        editor.erase_object(anchor->row, anchor->col);
    } else if (const std::optional<GridCell> decoration = find_decoration_at(row, col)) {
        editor.erase_decoration(decoration->row, decoration->col);
    } else if (editor.has_wall(row, col)) {
        editor.erase_wall(row, col);
    } else {
        editor.erase_ground(row, col);
    }
}

void MapPainter::clear_cell(int row, int col) {
    entities.clear_cell(row, col);

    const Zone& zone = editor.current_zone();
    if (zone.has_tile_at(uint16_t(col), uint16_t(row), TileLayer::FOREGROUND)) {
        editor.erase_object(row, col);
    }

    if (zone.has_tile_at(uint16_t(col), uint16_t(row), TileLayer::DECORATION)) {
        editor.erase_decoration(row, col);
    }

    editor.erase_wall(row, col);
    editor.erase_ground(row, col);
}

bool MapPainter::is_object_in_bounds(int row, int col, uint8_t footprint_w,
                                     uint8_t footprint_h) const {
    const Zone& zone = editor.current_zone();
    return row >= 0 && col >= 0 && col + footprint_w <= zone.width() &&
           row + footprint_h <= zone.height();
}

bool MapPainter::overlaps_other_object(int row, int col, uint8_t footprint_w,
                                       uint8_t footprint_h) const {
    const Zone& zone = editor.current_zone();
    for (int y = row; y < row + footprint_h; ++y) {
        for (int x = col; x < col + footprint_w; ++x) {
            uint16_t anchor_x = 0;
            uint16_t anchor_y = 0;
            if (zone.object_covers(uint16_t(x), uint16_t(y), anchor_x, anchor_y) &&
                (anchor_x != col || anchor_y != row)) {
                return true;
            }
        }
    }

    return false;
}

std::optional<GridCell> MapPainter::find_object_at(int row, int col) const {
    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;
    if (editor.current_zone().object_covers(uint16_t(col), uint16_t(row), anchor_x, anchor_y)) {
        return GridCell{anchor_y, anchor_x};
    }

    return scene.object_anchor_at(row, col);
}

std::optional<GridCell> MapPainter::find_decoration_at(int row, int col) const {
    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;
    if (editor.current_zone().object_covers(uint16_t(col), uint16_t(row), anchor_x, anchor_y,
                                            TileLayer::DECORATION)) {
        return GridCell{anchor_y, anchor_x};
    }

    return std::nullopt;
}

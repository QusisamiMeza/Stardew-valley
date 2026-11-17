#include "model/map_editor.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QStringList>
#include <cmath>

#include "map/map_parser.h"
#include "map/map_validator.h"
#include "map/map_writer.h"

MapEditor::MapEditor(): edited_map("Nuevo mapa"), dungeon(edited_map) {}

void MapEditor::load(const QString& path) { edited_map = MapParser().load(path.toStdString()); }

void MapEditor::save(const QString& path) {
    edited_map.set_name(map_name_from_file(path).toStdString());
    MapWriter().write(edited_map, path.toStdString());
}

Map& MapEditor::map() { return edited_map; }

const Map& MapEditor::map() const { return edited_map; }

DungeonEditor& MapEditor::dungeon_editor() { return dungeon; }

Zone& MapEditor::current_zone() { return *edited_map.find_zone(zone_id); }

const Zone& MapEditor::current_zone() const { return *edited_map.find_zone(zone_id); }

uint16_t MapEditor::current_zone_id() const { return zone_id; }

void MapEditor::select_zone(uint16_t new_zone_id) {
    zone_id = new_zone_id;
    if (asset && !belongs_to_zone(asset->id, current_zone().type())) {
        asset.reset();
    }
}

void MapEditor::select_asset(const QString& id, const QPixmap& pixmap, const AssetInfo& info) {
    asset = SelectedAsset{id, pixmap, info};
}

const std::optional<MapEditor::SelectedAsset>& MapEditor::selected_asset() const { return asset; }

void MapEditor::create_zones() {
    uint16_t id = 0;
    edited_map.add_zone(Zone(id++, ZoneType::FARM, 0, NEW_ZONE_WIDTH, NEW_ZONE_HEIGHT));
    edited_map.add_zone(Zone(id++, ZoneType::HOUSE, 0, NEW_ZONE_WIDTH, NEW_ZONE_HEIGHT));
    edited_map.add_zone(Zone(id++, ZoneType::BARN, 0, NEW_ZONE_WIDTH, NEW_ZONE_HEIGHT));
    edited_map.add_zone(Zone(id++, ZoneType::TOWN, 0, NEW_ZONE_WIDTH, NEW_ZONE_HEIGHT));
    edited_map.add_zone(
            Zone(id++, ZoneType::COMMUNITY_CENTER, 0, NEW_ZONE_WIDTH, NEW_ZONE_HEIGHT));
    dungeon.create_dungeon(id, NEW_ZONE_WIDTH, NEW_ZONE_HEIGHT);

    // TODO: BORRAR (punto de spawn harcodeado)
    EntitySpawn spawn;
    spawn.kind = EntityKind::SPAWN_POINT;
    spawn.x = 4.5f;
    spawn.y = 4.5f;
    spawn.label = PLAYER_SPAWN_LABEL;
    edited_map.zones().front().add_entity(spawn);
}

void MapEditor::complete_dungeon_portals() { dungeon.set_destination_cells(); }

std::vector<std::string> MapEditor::validation_errors() const {
    return MapValidator().validate(edited_map);
}

void MapEditor::resize_current_zone(uint16_t width, uint16_t height) {
    const Zone& old_zone = current_zone();
    if (width == old_zone.width() && height == old_zone.height()) {
        return;
    }

    Zone new_zone(old_zone.id(), old_zone.type(), old_zone.dungeon_level(), width, height);

    for (uint16_t y = 0; y < height && y < old_zone.height(); ++y) {
        for (uint16_t x = 0; x < width && x < old_zone.width(); ++x) {
            new_zone.set_tile(x, y, TileLayer::BACKGROUND,
                              old_zone.tile_index_at(x, y, TileLayer::BACKGROUND));

            if (!old_zone.has_tile_at(x, y, TileLayer::FOREGROUND)) {
                continue;
            }
            // Un objeto multi-tile cuya ancla sigue entrando pero el resto no, se descarta
            const Tile& object = old_zone.tile_at(x, y, TileLayer::FOREGROUND);
            if (x + object.footprint_w > width || y + object.footprint_h > height) {
                continue;
            }

            new_zone.set_tile(x, y, TileLayer::FOREGROUND,
                              old_zone.tile_index_at(x, y, TileLayer::FOREGROUND));
        }
    }

    for (const EntitySpawn& entity: old_zone.entities()) {
        if (new_zone.contains(entity.x, entity.y)) {
            new_zone.add_entity(entity);
        }
    }

    std::vector<Zone>& zones = edited_map.zones();
    zones.erase(zones.begin() + (&old_zone - zones.data()));
    edited_map.add_zone(new_zone);
}

bool MapEditor::is_walkable(int row, int col) const {
    return !current_zone().is_solid_at(uint16_t(col), uint16_t(row));
}

bool MapEditor::is_object_base(int row, int col) const {
    const Zone& zone = current_zone();
    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;
    if (!zone.object_covers(uint16_t(col), uint16_t(row), anchor_x, anchor_y)) {
        return false;
    }

    const Tile& object = zone.tile_at(anchor_x, anchor_y, TileLayer::FOREGROUND);
    return row == anchor_y + object.footprint_h - 1;
}

bool MapEditor::has_portal(int row, int col) const {
    return current_zone().find_entity_at(EntityKind::PORTAL, uint16_t(col), uint16_t(row)) !=
           nullptr;
}

const EntitySpawn* MapEditor::entity_at(int row, int col) const {
    for (const EntitySpawn& entity: current_zone().entities()) {
        const bool player_spawn =
                entity.kind == EntityKind::SPAWN_POINT && entity.label == PLAYER_SPAWN_LABEL;
        // TODO: revisar
        if (entity.kind != EntityKind::PORTAL && !player_spawn &&
            int(std::floor(entity.x)) == col && int(std::floor(entity.y)) == row) {
            return &entity;
        }
    }
    
    return nullptr;
}

QString MapEditor::map_name_from_file(const QString& path) const {
    QStringList words = QFileInfo(path).completeBaseName().split(QRegularExpression("[_-]"),
                                                                 Qt::SkipEmptyParts);
    for (QString& word: words) {
        word[0] = word[0].toUpper();
    }

    return words.join(' ');
}

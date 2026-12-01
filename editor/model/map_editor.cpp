#include "model/map_editor.h"

#include <QFileInfo>
#include <QRegularExpression>
#include <QStringList>
#include <cmath>

#include "map/map_parser.h"
#include "map/map_validator.h"
#include "map/map_writer.h"

const uint16_t DEFAULT_GROUND_INDEX = 0;

MapEditor::MapEditor(): edited_map("Nuevo mapa"), dungeon(edited_map) {}

void MapEditor::load(const QString& path) {
    edited_map = MapParser().load(path.toStdString());
    emit zone_changed();
}

void MapEditor::save(const QString& path) {
    edited_map.set_name(map_name_from_file(path).toStdString());
    MapWriter().write(edited_map, path.toStdString());
}

const Map& MapEditor::map() const { return edited_map; }

Zone& MapEditor::edited_zone() { return *edited_map.find_zone(zone_id); }

const Zone& MapEditor::current_zone() const { return *edited_map.find_zone(zone_id); }

uint16_t MapEditor::current_zone_id() const { return zone_id; }

void MapEditor::select_zone(uint16_t new_zone_id) {
    zone_id = new_zone_id;
    asset.reset();

    emit zone_changed();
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
    edited_map.add_zone(Zone(id++, ZoneType::COMMUNITY_CENTER, 0, NEW_ZONE_WIDTH, NEW_ZONE_HEIGHT));
    dungeon.create_dungeon(id, NEW_ZONE_WIDTH, NEW_ZONE_HEIGHT);

    emit zone_changed();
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
    new_zone.set_palette(old_zone.palette());

    for (uint16_t y = 0; y < height && y < old_zone.height(); ++y) {
        for (uint16_t x = 0; x < width && x < old_zone.width(); ++x) {
            new_zone.set_tile(x, y, TileLayer::BACKGROUND,
                              old_zone.tile_index_at(x, y, TileLayer::BACKGROUND));
            new_zone.set_tile(x, y, TileLayer::WALL, old_zone.tile_index_at(x, y, TileLayer::WALL));

            for (TileLayer layer: {TileLayer::DECORATION, TileLayer::FOREGROUND}) {
                if (!old_zone.has_tile_at(x, y, layer)) {
                    continue;
                }

                const Tile& object = old_zone.tile_at(x, y, layer);
                if (x + object.footprint_w > width || y + object.footprint_h > height) {
                    continue;
                }

                new_zone.set_tile(x, y, layer, old_zone.tile_index_at(x, y, layer));
            }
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

    emit zone_changed();
}

void MapEditor::place_tile(int row, int col, const Tile& tile) {
    clear_overlapped(row, col, tile);
    const uint16_t index = edited_map.add_tile(tile);
    edited_zone().set_tile(uint16_t(col), uint16_t(row), tile.layer, index);
    emit tile_changed(row, col, tile.layer);
}

void MapEditor::erase_object(int anchor_row, int anchor_col) {
    edited_zone().clear_tile(uint16_t(anchor_col), uint16_t(anchor_row), TileLayer::FOREGROUND);
    emit tile_changed(anchor_row, anchor_col, TileLayer::FOREGROUND);
}

void MapEditor::erase_decoration(int anchor_row, int anchor_col) {
    edited_zone().clear_tile(uint16_t(anchor_col), uint16_t(anchor_row), TileLayer::DECORATION);
    emit tile_changed(anchor_row, anchor_col, TileLayer::DECORATION);
}

void MapEditor::erase_wall(int row, int col) {
    if (!has_wall(row, col)) {
        return;
    }

    remove_flamethrower(row, col);
    edited_zone().clear_tile(uint16_t(col), uint16_t(row), TileLayer::WALL);
    emit tile_changed(row, col, TileLayer::WALL);
}

void MapEditor::erase_ground(int row, int col) {
    Zone& zone = edited_zone();
    const uint16_t x = uint16_t(col);
    const uint16_t y = uint16_t(row);
    if (zone.tile_index_at(x, y, TileLayer::BACKGROUND) == DEFAULT_GROUND_INDEX) {
        return;
    }

    zone.set_tile(x, y, TileLayer::BACKGROUND, DEFAULT_GROUND_INDEX);
    emit tile_changed(row, col, TileLayer::BACKGROUND);
}

void MapEditor::add_entity(const EntitySpawn& entity) {
    edited_zone().add_entity(entity);
    emit entity_changed(int(std::floor(entity.y)), int(std::floor(entity.x)));
}

void MapEditor::remove_entity(int row, int col) {
    const EntitySpawn* entity = entity_at(row, col);
    if (!entity) {
        return;
    }

    edited_zone().remove_entity_at(entity->kind, uint16_t(col), uint16_t(row));
    emit entity_changed(row, col);
}

void MapEditor::add_enemy_spawn(int row, int col) {
    add_entity(EntitySpawn{EntityKind::SPAWN_POINT, col + 0.5f, row + 0.5f, 0, 0.0f, 0.0f,
                           ENEMY_SPAWN_LABEL, ""});
}

void MapEditor::remove_enemy_spawn(int row, int col) {
    if (!has_enemy_spawn(row, col)) {
        return;
    }

    edited_zone().remove_entity_at(EntityKind::SPAWN_POINT, uint16_t(col), uint16_t(row));
    emit entity_changed(row, col);
}

void MapEditor::place_player_spawn(int row, int col) {
    if (const EntitySpawn* previous = player_spawn()) {
        const int previous_row = int(std::floor(previous->y));
        const int previous_col = int(std::floor(previous->x));
        edited_zone().remove_entity_at(EntityKind::SPAWN_POINT, uint16_t(previous_col),
                                       uint16_t(previous_row));
        emit entity_changed(previous_row, previous_col);
    }

    add_entity(EntitySpawn{EntityKind::SPAWN_POINT, col + 0.5f, row + 0.5f, 0, 0.0f, 0.0f,
                           PLAYER_SPAWN_LABEL, ""});
}

void MapEditor::remove_portal(int row, int col) {
    if (edited_zone().remove_entity_at(EntityKind::PORTAL, uint16_t(col), uint16_t(row))) {
        emit portal_changed(row, col);
    }
}

void MapEditor::add_portal(uint16_t origin_zone, int origin_row, int origin_col, int row, int col) {
    EntitySpawn portal;
    portal.kind = EntityKind::PORTAL;
    portal.x = origin_col + 0.5f;
    portal.y = origin_row + 0.5f;
    portal.target_zone = zone_id;
    portal.target_x = col + 0.5f;
    portal.target_y = row + 0.5f;
    edited_map.find_zone(origin_zone)->add_entity(portal);

    if (origin_zone == zone_id) {
        emit portal_changed(origin_row, origin_col);
    }
}

void MapEditor::place_dungeon_portal(int row, int col, const std::string& label,
                                     const std::string& asset_path) {
    dungeon.place_portal(edited_zone(), row, col, label, asset_path);
    emit portal_changed(row, col);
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

bool MapEditor::has_enemy_spawn(int row, int col) const {
    const EntitySpawn* spawn =
            current_zone().find_entity_at(EntityKind::SPAWN_POINT, uint16_t(col), uint16_t(row));
    return spawn != nullptr && spawn->label == ENEMY_SPAWN_LABEL;
}

bool MapEditor::has_player_spawn(int row, int col) const {
    const EntitySpawn* spawn =
            current_zone().find_entity_at(EntityKind::SPAWN_POINT, uint16_t(col), uint16_t(row));
    return spawn != nullptr && spawn->label == PLAYER_SPAWN_LABEL;
}

bool MapEditor::has_entity(int row, int col) const { return entity_at(row, col) != nullptr; }

TrapRules MapEditor::trap_rules() const { return TrapRules(edited_map, current_zone()); }

bool MapEditor::has_wall(int row, int col) const {
    return current_zone().has_tile_at(uint16_t(col), uint16_t(row), TileLayer::WALL);
}

const EntitySpawn* MapEditor::entity_at(int row, int col) const {
    const std::vector<EntitySpawn>& entities = current_zone().entities();
    for (auto entity = entities.rbegin(); entity != entities.rend(); ++entity) {
        const bool player_spawn =
                entity->kind == EntityKind::SPAWN_POINT && entity->label == PLAYER_SPAWN_LABEL;

        if (entity->kind != EntityKind::PORTAL && !player_spawn &&
            int(std::floor(entity->x)) == col && int(std::floor(entity->y)) == row) {
            return &*entity;
        }
    }

    return nullptr;
}

const EntitySpawn* MapEditor::player_spawn() const {
    for (const EntitySpawn& entity: current_zone().entities()) {
        // cppcheck-suppress useStlAlgorithm
        if (entity.kind == EntityKind::SPAWN_POINT && entity.label == PLAYER_SPAWN_LABEL) {
            return &entity;
        }
    }

    return nullptr;
}

bool MapEditor::can_create_portals() const { return dungeon.can_create_portals_in(current_zone()); }

bool MapEditor::can_place_enemy_spawns() const { return is_dungeon_level(); }

bool MapEditor::can_place_player_spawn() const { return current_zone().type() == ZoneType::FARM; }

bool MapEditor::can_place_traps() const { return is_dungeon_level(); }

bool MapEditor::is_dungeon_level() const {
    const Zone& zone = current_zone();
    return zone.type() == ZoneType::DUNGEON && zone.dungeon_level() != DUNGEON_ENTRANCE_LEVEL;
}

void MapEditor::remove_spikes(int row, int col) {
    const EntitySpawn* trap =
            current_zone().find_entity_at(EntityKind::TRAP, uint16_t(col), uint16_t(row));
    if (trap == nullptr || trap->label != TRAP_SPIKES_LABEL) {
        return;
    }

    remove_trap(row, col);
}

void MapEditor::remove_flamethrower(int row, int col) {
    const EntitySpawn* trap =
            current_zone().find_entity_at(EntityKind::TRAP, uint16_t(col), uint16_t(row));
    if (trap == nullptr || !is_flamethrower_label(trap->label)) {
        return;
    }

    remove_trap(row, col);
}

void MapEditor::remove_trap(int row, int col) {
    edited_zone().remove_entity_at(EntityKind::TRAP, uint16_t(col), uint16_t(row));
    emit entity_changed(row, col);
}

void MapEditor::remove_solid_entities(int row, int col) {
    for (EntityKind kind: {EntityKind::NPC, EntityKind::CHEST, EntityKind::BUNDLE}) {
        if (edited_zone().remove_entity_at(kind, uint16_t(col), uint16_t(row))) {
            emit entity_changed(row, col);
        }
    }
}

void MapEditor::clear_overlapped(int row, int col, const Tile& tile) {
    if (tile.is_solid) {
        for (int y = row; y < row + tile.footprint_h; ++y) {
            for (int x = col; x < col + tile.footprint_w; ++x) {
                remove_enemy_spawn(y, x);
                remove_spikes(y, x);
                remove_solid_entities(y, x);
            }
        }
    }

    if (tile.layer == TileLayer::WALL) {
        uint16_t anchor_x = 0;
        uint16_t anchor_y = 0;
        if (current_zone().object_covers(uint16_t(col), uint16_t(row), anchor_x, anchor_y)) {
            erase_object(anchor_y, anchor_x);
        }
    } else if (tile.layer == TileLayer::FOREGROUND) {
        for (int y = row; y < row + tile.footprint_h; ++y) {
            for (int x = col; x < col + tile.footprint_w; ++x) {
                erase_wall(y, x);
            }
        }
    } else if (tile.layer == TileLayer::DECORATION) {
        for (int y = row; y < row + tile.footprint_h; ++y) {
            for (int x = col; x < col + tile.footprint_w; ++x) {
                uint16_t anchor_x = 0;
                uint16_t anchor_y = 0;
                if (current_zone().object_covers(uint16_t(x), uint16_t(y), anchor_x, anchor_y,
                                                 TileLayer::DECORATION)) {
                    erase_decoration(anchor_y, anchor_x);
                }
            }
        }
    }
}

QString MapEditor::map_name_from_file(const QString& path) const {
    QStringList words = QFileInfo(path).completeBaseName().split(QRegularExpression("[_-]"),
                                                                 Qt::SkipEmptyParts);
    for (QString& word: words) {
        word[0] = word[0].toUpper();
    }

    return words.join(' ');
}

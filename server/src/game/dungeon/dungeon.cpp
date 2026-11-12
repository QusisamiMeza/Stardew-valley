#include "dungeon.h"

#include <map>
#include <utility>

namespace {
// Convierte el ItemType del mineral al ObjectType que entiende el protocolo.
// Se usa std::map (sin hash) porque ObjectType aún no tiene std::hash.
const std::map<ItemType, ObjectType> ITEM_TO_OBJECT{
        {ItemType::COAL, ObjectType::ROCK_COAL},
        {ItemType::LAPIS, ObjectType::ROCK_LAPIS},
        {ItemType::SILVER, ObjectType::ROCK_SILVER},
        {ItemType::GOLD, ObjectType::ROCK_GOLD},
};
}  // namespace

Dungeon::Dungeon(): mineral_catalog(), rooms() {}

void Dungeon::initialize(Map& world_map) {
    rooms.clear();

    for (auto& zone: world_map.zones()) {
        if (zone.type() != ZoneType::DUNGEON) {
            continue;
        }

        Room room(zone.id(), zone.dungeon_level());
        room.load_editor_hints(zone);
        room.spawn_minerals(zone, mineral_catalog, DEFAULT_MINERALS_PER_ROOM);
        room.spawn_enemies(zone);

        rooms.push_back(std::move(room));
    }
}

Room* Dungeon::find_room(uint16_t zone_id) {
    for (auto& room: rooms) {
        if (room.get_zone_id() == zone_id) {
            return &room;
        }
    }
    return nullptr;
}

bool Dungeon::handle_pickaxe(Player& player, Zone& zone, TilePos tile, uint16_t energy_cost) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return false;
    }

    return room->hit_rock(player, zone, tile, mineral_catalog, energy_cost);
}

bool Dungeon::handle_interaction(Player& player, Zone& zone, TilePos tile) {
    Room* room = find_room(zone.id());
    if (room == nullptr) {
        return false;
    }

    return room->open_chest(player, tile);
}

void Dungeon::advance_day(Map& world_map) {
    for (auto& room: rooms) {
        Zone* zone = world_map.find_zone(room.get_zone_id());
        if (zone == nullptr) {
            continue;
        }

        room.clear_minerals(*zone);
        room.spawn_minerals(*zone, mineral_catalog, DEFAULT_MINERALS_PER_ROOM);
        room.spawn_enemies(*zone);
    }
}

const std::vector<Room>& Dungeon::get_rooms() const { return rooms; }

const MineralCatalog& Dungeon::get_catalog() const { return mineral_catalog; }

void Dungeon::fill_snapshot(WorldSnapshot& out) const {
    for (const Room& room: rooms) {
        for (const MineralRock& rock: room.get_rocks()) {
            if (rock.is_destroyed()) {
                continue;
            }
            const auto it = ITEM_TO_OBJECT.find(rock.get_type());
            if (it == ITEM_TO_OBJECT.end()) {
                continue;  // tipo desconocido, no lo mandamos
            }
            const TilePos pos = rock.get_position();
            out.objects.push_back(WorldObjectSnapshot{
                    .object_id = rock.get_id(),
                    .type = it->second,
                    .pos_x = static_cast<float>(pos.x),
                    .pos_y = static_cast<float>(pos.y),
            });
        }
    }
}

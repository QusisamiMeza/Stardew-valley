#include "map_validator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

// Cantidad de niveles que la mazmorra debe tener
constexpr std::size_t DUNGEON_LEVEL_COUNT = 10;

// Nombres de cada tipo de zona, para los mensajes de error.
const std::map<ZoneType, std::string> ZONE_TYPE_LABELS = {
        {ZoneType::FARM, "granja"},
        {ZoneType::TOWN, "pueblo"},
        {ZoneType::DUNGEON, "mazmorra"},
        {ZoneType::BARN, "granero"},
        {ZoneType::HOUSE, "casa"},
};

MapValidator::MapValidator() {}

std::string MapValidator::zone_label(const Zone& zone) const {
    auto it = ZONE_TYPE_LABELS.find(zone.type());
    const std::string type_label = (it != ZONE_TYPE_LABELS.end()) ? it->second : "desconocida";
    return type_label + " " + std::to_string(zone.id());
}

std::size_t MapValidator::count_entities(const Zone& zone, EntityKind kind) const {
    const std::vector<EntitySpawn>& entities = zone.entities();
    return static_cast<std::size_t>(
            std::count_if(entities.begin(), entities.end(),
                          [kind](const EntitySpawn& entity) { return entity.kind == kind; }));
}

// Como se llama a cada tipo de entidad en los mensajes de error.
std::string MapValidator::entity_label(EntityKind kind) const {
    switch (kind) {
        case EntityKind::BED:
            return "Cama";
        case EntityKind::SPAWN_POINT:
            return "Punto de aparicion";
        case EntityKind::PORTAL:
            return "Portal";
        case EntityKind::NPC:
            return "NPC";
    }
    throw std::invalid_argument("MapValidator::entity_label: EntityKind desconocido");
}

void MapValidator::check_zone_dimensions(const Zone& zone, std::vector<std::string>& errors) const {
    if (zone.width() == 0 || zone.height() == 0) {
        errors.push_back(zone_label(zone) + ": la zona no puede tener ancho o alto 0");
        return;
    }

    const std::size_t expected =
            static_cast<std::size_t>(zone.width()) * static_cast<std::size_t>(zone.height());

    if (zone.tile_count() != expected) {
        errors.push_back(zone_label(zone) + ": la grilla tiene " +
                         std::to_string(zone.tile_count()) + " tiles pero deberia tener " +
                         std::to_string(expected));
    }
}

void MapValidator::check_layers(const Zone& zone, std::vector<std::string>& errors) const {
    const std::vector<Tile>& palette = zone.palette();
    // Tiles ya reportados por tener huella sin ser objetos, para avisar una vez por zona.
    std::set<uint16_t> reported_footprints;

    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            const std::string cell = " en (" + std::to_string(x) + ", " + std::to_string(y) + ")";

            for (std::size_t i = 0; i < static_cast<std::size_t>(TileLayer::LAYER_COUNT); ++i) {
                const TileLayer layer = static_cast<TileLayer>(i);
                const uint16_t index = zone.tile_index_at(x, y, layer);

                if (index == NO_TILE) {
                    if (layer == TileLayer::BACKGROUND) {
                        errors.push_back(zone_label(zone) + ": el fondo no tiene tile" + cell);
                    }
                    continue;
                }

                if (index >= palette.size()) {
                    errors.push_back(zone_label(zone) + ": el indice " + std::to_string(index) +
                                     " no existe en la paleta" + cell);
                    continue;
                }

                const Tile& tile = palette[index];
                if (tile.layer != layer) {
                    errors.push_back(zone_label(zone) + ": el tile '" + tile.id + "' es de capa '" +
                                     tile_layer_name(tile.layer) + "' y no puede ir en la capa '" +
                                     tile_layer_name(layer) + "'" + cell);
                }

                const bool multi_tile = tile.footprint_w > 1 || tile.footprint_h > 1;
                if (multi_tile && tile.layer != TileLayer::FOREGROUND &&
                    reported_footprints.insert(index).second) {
                    errors.push_back(zone_label(zone) + ": el tile '" + tile.id +
                                     "' tiene huella mayor a 1x1 pero no es de capa 'object'");
                }
            }
        }
    }
}

void MapValidator::check_unique_zone_ids(const Map& map, std::vector<std::string>& errors) const {
    std::map<uint16_t, std::size_t> first_zone_with_id;
    const std::vector<Zone>& zones = map.zones();
    for (std::size_t i = 0; i < zones.size(); ++i) {
        const uint16_t id = zones[i].id();
        auto inserted = first_zone_with_id.emplace(id, i);
        if (!inserted.second) {
            errors.push_back("las zonas en las posiciones " +
                             std::to_string(inserted.first->second) + " y " + std::to_string(i) +
                             " repiten el id " + std::to_string(id));
        }
    }
}

void MapValidator::check_farm(const Map& map, std::vector<std::string>& errors) const {
    const Zone* farm = map.farm_zone();

    if (farm == nullptr) {
        errors.push_back("el mapa no tiene una zona granja");
        return;
    }

    if (count_entities(*farm, EntityKind::SPAWN_POINT) == 0) {
        errors.push_back("la granja " + std::to_string(farm->id()) +
                         ": falta el punto de aparicion");
    }
}

void MapValidator::check_town(const Map& map, std::vector<std::string>& errors) const {
    bool found_town = false;
    std::size_t npc_count = 0;
    for (const Zone& zone: map.zones()) {

        if (zone.type() != ZoneType::TOWN) {
            continue;
        }

        found_town = true;
        npc_count += count_entities(zone, EntityKind::NPC);
    }

    if (!found_town) {
        errors.push_back("el mapa no tiene una zona pueblo");
    } else if (npc_count == 0) {
        errors.push_back("el pueblo: no tiene ningun NPC (mercaderes)");
    }
}

void MapValidator::check_dungeon(const Map& map, std::vector<std::string>& errors) const {
    std::map<uint8_t, std::size_t> zones_by_level;
    std::size_t dungeon_count = 0;
    const std::vector<Zone>& zones = map.zones();
    for (std::size_t i = 0; i < zones.size(); ++i) {
        if (zones[i].type() != ZoneType::DUNGEON) {
            continue;
        }

        ++dungeon_count;
        auto inserted = zones_by_level.emplace(zones[i].dungeon_level(), i);

        if (!inserted.second) {
            errors.push_back("la mazmorra: dos zonas repiten el nivel " +
                             std::to_string(zones[i].dungeon_level()));
        }
    }

    if (dungeon_count != DUNGEON_LEVEL_COUNT) {
        errors.push_back("la mazmorra: tiene " + std::to_string(dungeon_count) +
                         " niveles pero deberia tener " + std::to_string(DUNGEON_LEVEL_COUNT));
    }

    for (std::size_t level = 1; level <= DUNGEON_LEVEL_COUNT; ++level) {
        if (zones_by_level.find(static_cast<uint8_t>(level)) == zones_by_level.end()) {
            errors.push_back("la mazmorra: falta el nivel " + std::to_string(level));
        }
    }
}

void MapValidator::check_farm_interior(const Map& map, ZoneType type,
                                       std::vector<std::string>& errors) const {
    const std::vector<Zone>& zones = map.zones();
    const std::string label = ZONE_TYPE_LABELS.at(type);
    const std::size_t count = static_cast<std::size_t>(std::count_if(
            zones.begin(), zones.end(), [type](const Zone& zone) { return zone.type() == type; }));

    if (count == 0) {
        errors.push_back("el mapa no tiene una zona " + label);
        return;
    }
    if (count > 1) {
        errors.push_back("el mapa tiene " + std::to_string(count) + " zonas " + label +
                         " pero deberia tener una");
    }

    // Portales de la granja que llevan a cada zona del tipo
    std::map<uint16_t, std::size_t> entrances;
    for (const Zone& zone: zones) {
        if (zone.type() != ZoneType::FARM) {
            continue;
        }
        for (const EntitySpawn& entity: zone.entities()) {
            const Zone* target = map.find_zone(entity.target_zone);
            if (entity.kind == EntityKind::PORTAL && target != nullptr && target->type() == type) {
                ++entrances[target->id()];
            }
        }
    }

    for (const Zone& zone: zones) {
        if (zone.type() == type && entrances[zone.id()] == 0) {
            errors.push_back(zone_label(zone) + ": ningun portal de la granja lleva a esta zona");
        }
    }
}

void MapValidator::check_beds(const Map& map, std::vector<std::string>& errors) const {
    for (const Zone& zone: map.zones()) {
        const std::size_t beds = count_entities(zone, EntityKind::BED);
        if (zone.type() == ZoneType::HOUSE && beds == 0) {
            errors.push_back(zone_label(zone) + ": falta la cama del jugador");
        }
        if (zone.type() != ZoneType::HOUSE && beds > 0) {
            errors.push_back(zone_label(zone) + ": la cama solo puede ir en la casa");
        }
    }
}

void MapValidator::check_portals(const Map& map, std::vector<std::string>& errors) const {
    const std::vector<Zone>& zones = map.zones();
    for (std::size_t i = 0; i < zones.size(); ++i) {
        const std::vector<EntitySpawn>& entities = zones[i].entities();
        for (std::size_t j = 0; j < entities.size(); ++j) {
            if (entities[j].kind != EntityKind::PORTAL) {
                continue;
            }

            const Zone* target = map.find_zone(entities[j].target_zone);

            if (target == nullptr) {
                errors.push_back(zone_label(zones[i]) + ": el portal " + std::to_string(j) +
                                 " apunta a la zona inexistente " +
                                 std::to_string(entities[j].target_zone));
                continue;
            }

            if (!zones[i].can_connect_to(*target)) {
                errors.push_back(zone_label(zones[i]) + ": el portal " + std::to_string(j) +
                                 " lleva a " + zone_label(*target) +
                                 " pero esas zonas no se pueden conectar");
            }

            if (!target->contains(entities[j].target_x, entities[j].target_y) ||
                target->is_solid_at(static_cast<uint16_t>(std::floor(entities[j].target_x)),
                                    static_cast<uint16_t>(std::floor(entities[j].target_y)))) {
                errors.push_back(zone_label(zones[i]) + ": el portal " + std::to_string(j) +
                                 " apunta a una coordenada no caminable");
            }
        }
    }
}

void MapValidator::check_npc_names(const Map& map, std::vector<std::string>& errors) const {
    const std::vector<Zone>& zones = map.zones();
    for (std::size_t i = 0; i < zones.size(); ++i) {
        const std::vector<EntitySpawn>& entities = zones[i].entities();
        for (std::size_t j = 0; j < entities.size(); ++j) {
            if (entities[j].kind == EntityKind::NPC && entities[j].label.empty()) {
                errors.push_back(zone_label(zones[i]) + ": el NPC " + std::to_string(j) +
                                 " no tiene nombre");
            }
        }
    }
}


void MapValidator::check_walkable_entities(const Map& map, std::vector<std::string>& errors) const {
    const std::vector<Zone>& zones = map.zones();
    for (std::size_t i = 0; i < zones.size(); ++i) {
        const std::vector<EntitySpawn>& entities = zones[i].entities();
        for (std::size_t j = 0; j < entities.size(); ++j) {
            const EntityKind kind = entities[j].kind;
            if (kind != EntityKind::BED && kind != EntityKind::SPAWN_POINT &&
                kind != EntityKind::NPC) {
                continue;
            }

            if (!zones[i].contains(entities[j].x, entities[j].y)) {
                errors.push_back(zone_label(zones[i]) + ": " + entity_label(kind) + " " +
                                 std::to_string(j) + " esta fuera de la zona");
                continue;
            }

            const uint16_t tile_x = static_cast<uint16_t>(std::floor(entities[j].x));
            const uint16_t tile_y = static_cast<uint16_t>(std::floor(entities[j].y));

            if (zones[i].is_solid_at(tile_x, tile_y)) {
                errors.push_back(zone_label(zones[i]) + ": " + entity_label(kind) + " " +
                                 std::to_string(j) + " esta sobre un tile solido");
            }
        }
    }
}

std::vector<std::string> MapValidator::validate(const Map& map) const {
    std::vector<std::string> errors;

    if (map.zones().empty()) {
        errors.push_back("el mapa no tiene ninguna zona");
        return errors;
    }

    check_unique_zone_ids(map, errors);
    for (const Zone& zone: map.zones()) {
        check_zone_dimensions(zone, errors);
        check_layers(zone, errors);
    }
    check_farm(map, errors);
    check_town(map, errors);
    check_dungeon(map, errors);
    check_farm_interior(map, ZoneType::BARN, errors);
    check_farm_interior(map, ZoneType::HOUSE, errors);
    check_beds(map, errors);
    check_portals(map, errors);
    check_npc_names(map, errors);
    check_walkable_entities(map, errors);

    return errors;
}

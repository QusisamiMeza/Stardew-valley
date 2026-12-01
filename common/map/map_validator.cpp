#include "map_validator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "trap_rules.h"

const std::map<ZoneType, std::string> ZONE_TYPE_LABELS = {
        {ZoneType::FARM, "granja"},      {ZoneType::TOWN, "pueblo"},
        {ZoneType::DUNGEON, "mazmorra"}, {ZoneType::BARN, "granero"},
        {ZoneType::HOUSE, "casa"},       {ZoneType::COMMUNITY_CENTER, "centro comunitario"},
};

const std::map<ZoneType, std::vector<ZoneType>> REQUIRED_INTERIORS = {
        {ZoneType::FARM, {ZoneType::HOUSE, ZoneType::BARN}},
        {ZoneType::TOWN, {ZoneType::COMMUNITY_CENTER}},
};

const std::map<ZoneType, ZoneType> REQUIRED_PORTALS = {
        {ZoneType::HOUSE, ZoneType::FARM},
        {ZoneType::BARN, ZoneType::FARM},
        {ZoneType::COMMUNITY_CENTER, ZoneType::TOWN},
        {ZoneType::FARM, ZoneType::TOWN},
        {ZoneType::TOWN, ZoneType::FARM},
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

std::size_t MapValidator::count_entities(const Zone& zone, EntityKind kind,
                                         const std::string& label) const {
    const std::vector<EntitySpawn>& entities = zone.entities();
    return static_cast<std::size_t>(std::count_if(
            entities.begin(), entities.end(), [kind, &label](const EntitySpawn& entity) {
                return entity.kind == kind && entity.label == label;
            }));
}

// Como se llama a cada tipo de entidad en los mensajes de error.
std::string MapValidator::entity_label(EntityKind kind) const {
    switch (kind) {
        case EntityKind::SPAWN_POINT:
            return "Punto de aparicion";
        case EntityKind::PORTAL:
            return "Portal";
        case EntityKind::NPC:
            return "NPC";
        case EntityKind::CHEST:
            return "Cofre";
        case EntityKind::BUNDLE:
            return "Set";
        case EntityKind::TRAP:
            return "Trampa";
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

                if (layer == TileLayer::WALL && !tile.is_solid) {
                    errors.push_back(zone_label(zone) + ": el tile '" + tile.id +
                                     "' es una pared y tiene que ser sólido" + cell);
                }

                const bool multi_tile = tile.footprint_w > 1 || tile.footprint_h > 1;
                const bool has_footprint =
                        tile.layer == TileLayer::DECORATION || tile.layer == TileLayer::FOREGROUND;
                if (multi_tile && !has_footprint && reported_footprints.insert(index).second) {
                    errors.push_back(zone_label(zone) + ": el tile '" + tile.id +
                                     "' tiene huella mayor a 1x1 pero no es de capa 'decoration' "
                                     "ni 'object'");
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

    const std::size_t spawns = count_entities(*farm, EntityKind::SPAWN_POINT, PLAYER_SPAWN_LABEL);
    if (spawns == 0) {
        errors.push_back(zone_label(*farm) + ": falta el punto de aparicion del jugador");
    } else if (spawns > 1) {
        errors.push_back(zone_label(*farm) + ": tiene " + std::to_string(spawns) +
                         " puntos de aparicion del jugador");
    }
}

void MapValidator::check_town(const Map& map, std::vector<std::string>& errors) const {
    bool found_town = false;
    for (const Zone& zone: map.zones()) {
        if (zone.type() != ZoneType::TOWN) {
            continue;
        }

        found_town = true;
        check_merchants(zone, errors);
    }

    if (!found_town) {
        errors.push_back("el mapa no tiene una zona pueblo");
    }
}

void MapValidator::check_merchants(const Zone& town, std::vector<std::string>& errors) const {
    for (const std::string& merchant: MERCHANT_LABELS) {
        const std::size_t count = count_entities(town, EntityKind::NPC, merchant);
        if (count == 0) {
            errors.push_back(zone_label(town) + ": falta el comerciante '" + merchant + "'");
        } else if (count > 1) {
            errors.push_back(zone_label(town) + ": tiene " + std::to_string(count) +
                             " comerciantes '" + merchant + "'");
        }
    }
}

void MapValidator::check_dungeon(const Map& map, std::vector<std::string>& errors) const {
    check_dungeon_levels(map, errors);
    check_dungeon_portals(map, errors);
    check_dungeon_chests(map, errors);
    check_dungeon_enemy_spawns(map, errors);
    check_dungeon_traps(map, errors);
}

void MapValidator::check_dungeon_chests(const Map& map, std::vector<std::string>& errors) const {
    for (const Zone& zone: map.zones()) {
        const std::size_t chests = count_entities(zone, EntityKind::CHEST);
        const bool is_level =
                zone.type() == ZoneType::DUNGEON && zone.dungeon_level() != DUNGEON_ENTRANCE_LEVEL;
        if (!is_level) {
            if (chests > 0) {
                errors.push_back(zone_label(zone) +
                                 ": los cofres solo van en los niveles 1 a 10 de la mazmorra");
            }
            continue;
        }

        if (chests < MIN_CHESTS_PER_LEVEL) {
            errors.push_back(dungeon_label(zone) + ": tiene que tener al menos " +
                             std::to_string(MIN_CHESTS_PER_LEVEL) + " cofre");
        } else if (chests > MAX_CHESTS_PER_LEVEL) {
            errors.push_back(dungeon_label(zone) + ": tiene " + std::to_string(chests) +
                             " cofres pero el maximo es " + std::to_string(MAX_CHESTS_PER_LEVEL));
        }
    }
}

void MapValidator::check_dungeon_enemy_spawns(const Map& map,
                                              std::vector<std::string>& errors) const {
    for (const Zone& zone: map.zones()) {
        std::size_t spawns = 0;
        for (const EntitySpawn& entity: zone.entities()) {
            if (entity.kind != EntityKind::SPAWN_POINT || entity.label != ENEMY_SPAWN_LABEL) {
                continue;
            }
            ++spawns;

            const uint16_t x = static_cast<uint16_t>(std::floor(entity.x));
            const uint16_t y = static_cast<uint16_t>(std::floor(entity.y));
            if (zone.is_solid_at(x, y)) {
                errors.push_back(zone_label(zone) + ": el spawn de enemigos en (" +
                                 std::to_string(x) + ", " + std::to_string(y) +
                                 ") está sobre una celda sólida");
            }
        }

        const bool is_level =
                zone.type() == ZoneType::DUNGEON && zone.dungeon_level() != DUNGEON_ENTRANCE_LEVEL;
        if (!is_level) {
            if (spawns > 0) {
                errors.push_back(zone_label(zone) +
                                 ": los spawns de enemigos solo van en los niveles 1 a 10 de la "
                                 "mazmorra");
            }
            continue;
        }

        if (spawns < MIN_ENEMY_SPAWNS_PER_LEVEL) {
            errors.push_back(dungeon_label(zone) + ": tiene " + std::to_string(spawns) +
                             " spawns de enemigos pero el mínimo es " +
                             std::to_string(MIN_ENEMY_SPAWNS_PER_LEVEL));
        } else if (spawns > MAX_ENEMY_SPAWNS_PER_LEVEL) {
            errors.push_back(dungeon_label(zone) + ": tiene " + std::to_string(spawns) +
                             " spawns de enemigos pero el máximo es " +
                             std::to_string(MAX_ENEMY_SPAWNS_PER_LEVEL));
        }
    }
}

void MapValidator::check_dungeon_traps(const Map& map, std::vector<std::string>& errors) const {
    for (const Zone& zone: map.zones()) {
        const TrapRules rules(map, zone);
        std::size_t spikes = 0;
        std::size_t flamethrowers = 0;
        for (const EntitySpawn& entity: zone.entities()) {
            if (entity.kind != EntityKind::TRAP) {
                continue;
            }

            const uint16_t x = static_cast<uint16_t>(std::floor(entity.x));
            const uint16_t y = static_cast<uint16_t>(std::floor(entity.y));
            const std::string cell = " en (" + std::to_string(x) + ", " + std::to_string(y) + ")";
            if (entity.label == TRAP_SPIKES_LABEL) {
                ++spikes;
                if (zone.is_solid_at(x, y)) {
                    errors.push_back(zone_label(zone) + ": los pinches" + cell +
                                     " están sobre una celda sólida");
                } else if (rules.is_reserved(x, y)) {
                    errors.push_back(zone_label(zone) + ": los pinches" + cell +
                                     " están sobre la llegada de un portal o la salida al nivel "
                                     "siguiente");
                }
            } else if (is_flamethrower_label(entity.label)) {
                ++flamethrowers;
                check_flamethrower(zone, rules, entity, errors);
            } else {
                errors.push_back(zone_label(zone) + ": la trampa '" + entity.label + "'" + cell +
                                 " no es un tipo de trampa conocido");
            }
        }

        const bool is_level =
                zone.type() == ZoneType::DUNGEON && zone.dungeon_level() != DUNGEON_ENTRANCE_LEVEL;
        if (!is_level) {
            if (spikes + flamethrowers > 0) {
                errors.push_back(zone_label(zone) +
                                 ": las trampas solo van en los niveles 1 a 10 de la mazmorra");
            }
            continue;
        }

        check_trap_count(zone, "pinches", spikes, errors);
        check_trap_count(zone, "lanzallamas", flamethrowers, errors);
    }
}

void MapValidator::check_flamethrower(const Zone& zone, const TrapRules& rules,
                                      const EntitySpawn& flamethrower,
                                      std::vector<std::string>& errors) const {
    const int x = static_cast<int>(std::floor(flamethrower.x));
    const int y = static_cast<int>(std::floor(flamethrower.y));
    const std::string label = zone_label(zone) + ": el lanzallamas en (" + std::to_string(x) +
                              ", " + std::to_string(y) + ")";

    if (!zone.in_bounds(uint16_t(x), uint16_t(y)) ||
        !zone.has_tile_at(uint16_t(x), uint16_t(y), TileLayer::WALL)) {
        errors.push_back(label + " no está sobre una pared");
    }

    const std::optional<std::pair<int, int>> flame = rules.flame_target(x, y, flamethrower.label);
    if (!flame) {
        errors.push_back(label + " no indica hacia dónde dispara ('" + flamethrower.label + "')");
        return;
    }

    const auto [flame_x, flame_y] = *flame;
    if (flame_x < 0 || flame_y < 0 || !zone.in_bounds(uint16_t(flame_x), uint16_t(flame_y)) ||
        zone.is_solid_at(uint16_t(flame_x), uint16_t(flame_y))) {
        errors.push_back(label + " no tiene hacia dónde disparar");
    } else if (!rules.is_valid_flame_target(flame_x, flame_y)) {
        errors.push_back(label + " dispara sobre una celda protegida u ocupada (" +
                         std::to_string(flame_x) + ", " + std::to_string(flame_y) + ")");
    }
}

void MapValidator::check_trap_count(const Zone& zone, const std::string& label, std::size_t count,
                                    std::vector<std::string>& errors) const {
    if (count < MIN_TRAPS_PER_TYPE_PER_LEVEL) {
        errors.push_back(dungeon_label(zone) + ": tiene " + std::to_string(count) + " trampas '" +
                         label + "' pero el mínimo es " +
                         std::to_string(MIN_TRAPS_PER_TYPE_PER_LEVEL));
    } else if (count > MAX_TRAPS_PER_TYPE_PER_LEVEL) {
        errors.push_back(dungeon_label(zone) + ": tiene " + std::to_string(count) + " trampas '" +
                         label + "' pero el máximo es " +
                         std::to_string(MAX_TRAPS_PER_TYPE_PER_LEVEL));
    }
}

std::string MapValidator::dungeon_label(const Zone& zone) const {
    return "mazmorra nivel " + std::to_string(zone.dungeon_level());
}

void MapValidator::check_dungeon_levels(const Map& map, std::vector<std::string>& errors) const {
    std::set<uint8_t> levels;
    std::size_t level_count = 0;  // sin contar la entrada
    for (const Zone& zone: map.zones()) {
        if (zone.type() != ZoneType::DUNGEON) {
            continue;
        }

        const uint8_t level = zone.dungeon_level();
        if (level > DUNGEON_LAST_LEVEL) {
            errors.push_back("la mazmorra: el nivel " + std::to_string(level) + " no existe");
            continue;
        }
        if (!levels.insert(level).second) {
            errors.push_back("la mazmorra: dos zonas repiten el nivel " + std::to_string(level));
        }
        if (level != DUNGEON_ENTRANCE_LEVEL) {
            ++level_count;
        }
    }

    if (level_count != DUNGEON_LAST_LEVEL) {
        errors.push_back("la mazmorra: tiene " + std::to_string(level_count) +
                         " niveles pero deberia tener " + std::to_string(DUNGEON_LAST_LEVEL));
    }
    if (levels.count(DUNGEON_ENTRANCE_LEVEL) == 0) {
        errors.push_back("la mazmorra: falta la entrada (nivel 0)");
    }
    for (uint8_t level = DUNGEON_ENTRANCE_LEVEL + 1; level <= DUNGEON_LAST_LEVEL; ++level) {
        if (levels.count(level) == 0) {
            errors.push_back("la mazmorra: falta el nivel " + std::to_string(level));
        }
    }
}

void MapValidator::check_dungeon_portals(const Map& map, std::vector<std::string>& errors) const {
    bool town_leads_to_entrance = false;

    for (const Zone& zone: map.zones()) {
        if (zone.type() == ZoneType::TOWN) {
            for (const EntitySpawn& entity: zone.entities()) {
                const Zone* target = map.find_zone(entity.target_zone);
                if (entity.kind == EntityKind::PORTAL && target != nullptr &&
                    target->type() == ZoneType::DUNGEON) {
                    town_leads_to_entrance = true;  // can_connect_to solo deja ir a la entrada
                }
            }
        }
        if (zone.type() != ZoneType::DUNGEON || zone.dungeon_level() > DUNGEON_LAST_LEVEL) {
            continue;
        }

        const bool is_entrance = zone.dungeon_level() == DUNGEON_ENTRANCE_LEVEL;
        std::size_t next_count = 0;
        std::size_t exit_count = 0;
        bool leads_to_town = false;

        for (const EntitySpawn& entity: zone.entities()) {
            if (entity.kind != EntityKind::PORTAL) {
                continue;
            }
            const Zone* target = map.find_zone(entity.target_zone);
            if (target == nullptr) {
                continue;  // lo reporta check_portals
            }

            if (target->type() == ZoneType::TOWN) {
                leads_to_town = true;
            } else if (entity.label == PORTAL_NEXT_LABEL) {
                ++next_count;
                check_next_portal_target(zone, *target, errors);
            } else if (entity.label == PORTAL_EXIT_LABEL) {
                ++exit_count;
                if (target->dungeon_level() != DUNGEON_ENTRANCE_LEVEL) {
                    errors.push_back(dungeon_label(zone) +
                                     ": el portal exit tiene que llevar a la entrada");
                }
            } else {
                errors.push_back(dungeon_label(zone) +
                                 ": un portal de la mazmorra tiene que ser next o exit");
            }
        }

        check_portal_count(zone, PORTAL_NEXT_LABEL, next_count, errors);
        if (!is_entrance) {
            check_portal_count(zone, PORTAL_EXIT_LABEL, exit_count, errors);
        }
        if (is_entrance && !leads_to_town) {
            errors.push_back(dungeon_label(zone) + ": falta la salida al pueblo");
        }
    }

    if (!town_leads_to_entrance) {
        errors.push_back("el pueblo: ningun portal lleva a la entrada de la mazmorra");
    }
}

void MapValidator::check_next_portal_target(const Zone& zone, const Zone& target,
                                            std::vector<std::string>& errors) const {
    const uint8_t level = zone.dungeon_level();
    const uint8_t expected =
            level == DUNGEON_LAST_LEVEL ? DUNGEON_ENTRANCE_LEVEL : uint8_t(level + 1);
    if (target.dungeon_level() != expected) {
        errors.push_back(dungeon_label(zone) + ": el portal next tiene que llevar al nivel " +
                         std::to_string(expected));
    }
}

void MapValidator::check_portal_count(const Zone& zone, const std::string& label, std::size_t count,
                                      std::vector<std::string>& errors) const {
    if (count == 0) {
        errors.push_back(dungeon_label(zone) + ": falta el portal " + label);
    } else if (count > 1) {
        errors.push_back(dungeon_label(zone) + ": tiene " + std::to_string(count) + " portales " +
                         label);
    }
}

void MapValidator::check_interiors(const Map& map, std::vector<std::string>& errors) const {
    for (const auto& [parent_type, interiors]: REQUIRED_INTERIORS) {
        for (const Zone& parent: map.zones()) {
            if (parent.type() != parent_type) {
                continue;
            }
            for (ZoneType interior: interiors) {
                check_interior(map, parent, interior, errors);
            }
        }
    }
}

void MapValidator::check_interior(const Map& map, const Zone& zone, ZoneType interior_zone,
                                  std::vector<std::string>& errors) const {
    const std::size_t count = count_zones(map, interior_zone);
    if (count != 1) {
        errors.push_back(zone_label(zone) + ": tiene que tener una zona " +
                         ZONE_TYPE_LABELS.at(interior_zone) + " y el mapa tiene " +
                         std::to_string(count));
        return;
    }
    if (!has_portal_to(map, zone, interior_zone)) {
        errors.push_back(zone_label(zone) + ": ningun portal lleva a la zona " +
                         ZONE_TYPE_LABELS.at(interior_zone));
    }
}

void MapValidator::check_required_portals(const Map& map, std::vector<std::string>& errors) const {
    for (const Zone& zone: map.zones()) {
        const auto it = REQUIRED_PORTALS.find(zone.type());
        if (it == REQUIRED_PORTALS.end()) {
            continue;
        }

        const ZoneType target_type = it->second;
        if (!has_portal_to(map, zone, target_type)) {
            errors.push_back(zone_label(zone) + ": ningun portal lleva a la zona " +
                             ZONE_TYPE_LABELS.at(target_type));
        }
    }
}

std::size_t MapValidator::count_zones(const Map& map, ZoneType type) const {
    const std::vector<Zone>& zones = map.zones();
    return static_cast<std::size_t>(std::count_if(
            zones.begin(), zones.end(), [type](const Zone& zone) { return zone.type() == type; }));
}

bool MapValidator::has_portal_to(const Map& map, const Zone& zone, ZoneType target_type) const {
    for (const EntitySpawn& entity: zone.entities()) {
        const Zone* target = map.find_zone(entity.target_zone);
        if (entity.kind == EntityKind::PORTAL && target != nullptr &&
            target->type() == target_type) {
            return true;
        }
    }
    return false;
}

void MapValidator::check_community_center_bundles(const Map& map,
                                                  std::vector<std::string>& errors) const {
    for (const Zone& zone: map.zones()) {
        if (zone.type() != ZoneType::COMMUNITY_CENTER) {
            if (count_entities(zone, EntityKind::BUNDLE) > 0) {
                errors.push_back(zone_label(zone) + ": los sets solo van en el centro comunitario");
            }
            continue;
        }

        for (const std::string& label: BUNDLE_LABELS) {
            const std::size_t count = count_entities(zone, EntityKind::BUNDLE, label);
            if (count == 0) {
                errors.push_back(zone_label(zone) + ": falta el set " + label);
            } else if (count > 1) {
                errors.push_back(zone_label(zone) + ": tiene " + std::to_string(count) + " sets " +
                                 label);
            }
        }

        for (const EntitySpawn& entity: zone.entities()) {
            const bool known = std::find(BUNDLE_LABELS.begin(), BUNDLE_LABELS.end(),
                                         entity.label) != BUNDLE_LABELS.end();
            if (entity.kind == EntityKind::BUNDLE && !known) {
                errors.push_back(zone_label(zone) + ": el set '" + entity.label + "' no existe");
            }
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
            if (kind != EntityKind::SPAWN_POINT && kind != EntityKind::NPC &&
                kind != EntityKind::CHEST) {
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
    check_interiors(map, errors);
    check_required_portals(map, errors);
    check_community_center_bundles(map, errors);
    check_portals(map, errors);
    check_npc_names(map, errors);
    check_walkable_entities(map, errors);

    return errors;
}

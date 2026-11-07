#include "world.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <utility>
#include <vector>

#include "farm/crop.h"

const Position DEFAULT_SPAWN_POSITION(1.0f, 1.0f);

// TEMPORAL: sin el mercado de Pierre no hay forma de conseguir semillas, asi
// que todos arrancan con unas cuantas de cada tipo para poder probar la
// plantacion. Esto sale cuando exista la compra.
constexpr uint8_t STARTING_SEEDS_PER_CROP = 5;

World::World(Map world_map, GameConfig game_config):
        world_map(std::move(world_map)),
        config(std::move(game_config)),
        clock(config.day_speed),
        players() {}

bool World::add_restored_player(uint32_t id, const PlayerSave& save) {
    if (players.count(id) != 0 || has_player_name(save.name)) {
        return false;
    }

    const Zone* target_zone = world_map.find_zone(save.zone_id);
    Position target_pos(save.pos_x, save.pos_y);

    if (target_zone == nullptr) {
        target_zone = world_map.farm_zone();
        if (target_zone == nullptr) {
            return false;
        }
        target_pos = spawn_point_in(*target_zone);
    }

    Player player(id, save.name, save.appearance, target_zone->id(), target_pos, config.player);
    player.restore_from_save(save);

    if (save.zone_id != target_zone->id()) {
        player.set_position(target_pos);
        player.set_zone_id(target_zone->id());
    }

    players.emplace(id, std::move(player));
    return true;
}

std::vector<PlayerSave> World::save_players() const {
    std::vector<PlayerSave> result;
    result.reserve(players.size());
    for (const auto& [id, player]: players) {
        result.push_back(player.to_save());
    }
    return result;
}

std::vector<FarmTileSave> World::save_farm() const { return farm.to_save(); }

void World::restore_farm(const std::vector<FarmTileSave>& tiles) { farm.restore(tiles); }

bool World::set_map(const Map& new_map) {
    if (!players.empty()) {
        return false;
    }

    world_map = new_map;
    return true;
}

bool World::add_player(uint32_t id, const std::string& name, PlayerAppearance appearance,
                       std::string token_hash) {
    if (players.count(id) != 0) {
        return false;
    }

    const Zone* spawn_zone = world_map.farm_zone();

    if (spawn_zone == nullptr) {
        return false;
    }

    const uint16_t spawn_zone_id = spawn_zone->id();
    const Position spawn = spawn_point_in(*spawn_zone);
    Player new_player = Player(id, name, appearance, spawn_zone_id, spawn, config.player);
    new_player.set_token_hash(std::move(token_hash));
    // añadir sus herramientas por default;
    for (ItemType tool: STARTING_TOOLS) {
        new_player.add_item(tool, 1);
    }
    // Sale de la tabla para que no haya una segunda lista de semillas que se
    // desincronice. Deja el inventario en 8 de 9 slots: otra razon por la que
    // es temporal.
    for (const CropData& crop: all_crops()) {
        new_player.add_item(crop.seed, STARTING_SEEDS_PER_CROP);
    }
    players.emplace(id, std::move(new_player));
    return true;
}

void World::remove_player(uint32_t id) { players.erase(id); }

bool World::has_player(uint32_t id) const { return players.count(id) != 0; }

bool World::has_player_name(const std::string& name) const {
    return std::any_of(players.begin(), players.end(),
                       [&name](const auto& entry) { return entry.second.name() == name; });
}

std::optional<uint32_t> World::player_id_by_name(const std::string& name) const {
    for (const auto& [id, player_ref]: players) {
        if (player_ref.name() == name) {
            return id;
        }
    }
    return std::nullopt;
}

std::size_t World::player_count() const { return players.size(); }

const Player* World::player(uint32_t id) const {
    auto it = players.find(id);
    if (it == players.end()) {
        return nullptr;
    }
    return &it->second;
}

void World::set_player_health(uint32_t id, uint16_t amount) {
    auto it = players.find(id);
    if (it != players.end()) {
        it->second.set_health(amount);
    }
}

void World::set_player_energy(uint32_t id, uint16_t amount) {
    auto it = players.find(id);
    if (it != players.end()) {
        it->second.set_energy(amount);
    }
}

void World::add_player_gold(uint32_t id, uint32_t amount) {
    auto it = players.find(id);
    if (it != players.end()) {
        it->second.add_gold(amount);
    }
}

void World::remove_player_gold(uint32_t id, uint32_t amount) {
    auto it = players.find(id);
    if (it != players.end()) {
        it->second.remove_gold(amount);
    }
}

void World::water_all_farm() { farm.water_all(); }

const Farm& World::get_farm() const { return farm; }

void World::apply_command(uint32_t id, const MoveInput& input) {
    auto it = players.find(id);
    if (it == players.end()) {
        return;
    }
    it->second.set_move_input(input);
}

void World::apply_action(uint32_t id, const Action& action) {
    auto it = players.find(id);
    if (it == players.end()) {
        return;
    }
    Player& actor = it->second;

    switch (action.type) {
        case ActionType::SELECT_SLOT:
            // No toca el mundo ni cuesta energia: no pasa por ningun guard.
            actor.select_slot(action.item_slot);
            break;

        case ActionType::USE_TOOL:
            use_tool(actor);
            break;

        case ActionType::INTERACT:
        case ActionType::GIVE_GIFT:
            // TODO: necesitan el guard (consciente, no ocupado, al alcance)
            // Por ahora se descartan.
            break;
    }
}

bool World::update(float delta_seconds) {
    // El reloj se detiene solo al llegar a las 2:00. Terminar el dia no es
    // decision del World: el enunciado pide el Ok de todos los jugadores
    // conectados, asi que esto solo avisa y el game loop resuelve.
    const bool day_ended = clock.advance(delta_seconds);

    for (auto& [id, current_player]: players) {
        const Zone* zone = zone_of(current_player);
        if (zone == nullptr) {
            continue;
        }
        move_player(*zone, current_player, current_player.next_position(delta_seconds));
        check_portal(current_player);
    }

    return day_ended;
}

uint16_t World::game_time_minutes() const { return clock.minute_of_day(); }

uint8_t World::current_day() const { return clock.day(); }

bool World::is_day_ending() const { return clock.is_day_over(); }

void World::advance_day() {
    clock.start_new_day();

    // El enunciado distingue dos despertares: a tope el que llego a su cama
    // antes de las 2:00, a la mitad el que no llego o cayo inconsciente.
    // Todavia no hay cabaña ni cama, asi que por ahora todos caen en el
    // segundo caso.
    for (auto& player: players) {
        player.second.restore_half();
    }

    // Los cultivos que tomaron el agua que pedian crecen un dia, y la tierra
    // arada se seca: los riegos se cuentan por dia.
    farm.advance_day();

    // TODO: el restore_full de los que si durmieron en su cama.
}

const Zone* World::zone_of(const Player& player_ref) const {
    return world_map.find_zone(player_ref.zone_id());
}

void World::move_player(const Zone& zone, Player& player_ref, Position target) {
    Position current = player_ref.position();

    // Se prueba eje por eje: aunque X no entre, se prueba Y
    // sobre la X que quedo, y asi contra un obstaculo el jugador desliza en
    // vez de trabarse.
    if (can_stand_at(zone, player_ref, Position(target.x, current.y))) {
        current.x = target.x;
    }

    if (can_stand_at(zone, player_ref, Position(current.x, target.y))) {
        current.y = target.y;
    }

    player_ref.set_position(current);
}

bool World::can_stand_at(const Zone& zone, const Player& player_ref, Position feet) const {
    if (zone.is_solid_at(tile_coord(feet.x), tile_coord(feet.y))) {
        return false;
    }

    Body candidate = player_ref.get_body();
    candidate.pos = feet;
    return !hits_another_player(player_ref, candidate);
}

bool World::hits_another_player(const Player& to_move, const Body& candidate) const {
    for (const auto& [id, other]: players) {
        if (other == to_move) {
            continue;
        }
        if (candidate.collides_with(other.get_body())) {
            return true;
        }
    }
    return false;
}

void World::check_portal(Player& player_ref) {
    const Zone* zone = zone_of(player_ref);
    if (zone == nullptr) {
        return;
    }

    const EntitySpawn* portal = portal_at(*zone, player_ref.position());

    if (portal == nullptr) {
        player_ref.set_portal_latched(false);
        return;
    }

    if (player_ref.is_portal_latched()) {
        return;
    }

    const Zone* destination = world_map.find_zone(portal->target_zone);

    if (destination == nullptr) {
        return;
    }

    player_ref.set_zone_id(destination->id());
    player_ref.set_position(Position(portal->target_x, portal->target_y));
    player_ref.set_portal_latched(true);
}

const EntitySpawn* World::portal_at(const Zone& zone, Position pos) const {
    const std::vector<EntitySpawn>& entities = zone.entities();
    auto it =
            std::find_if(entities.begin(), entities.end(), [this, pos](const EntitySpawn& entity) {
                return entity.kind == EntityKind::PORTAL &&
                       tile_coord(entity.x) == tile_coord(pos.x) &&
                       tile_coord(entity.y) == tile_coord(pos.y);
            });
    return it != entities.end() ? &*it : nullptr;
}

uint16_t World::tile_coord(float value) const {
    const float floored = std::floor(value);
    if (floored < 0.0f || floored > static_cast<float>(UINT16_MAX)) {
        return UINT16_MAX;
    }
    return static_cast<uint16_t>(floored);
}

Position World::spawn_point_in(const Zone& zone) const {
    const EntitySpawn* spawn = zone.find_entity(EntityKind::SPAWN_POINT);
    if (spawn == nullptr) {
        return DEFAULT_SPAWN_POSITION;
    }
    return Position(spawn->x, spawn->y);
}

void World::use_tool(Player& player_ref) {
    // Un jugador inconsciente no actua: su dia termino.
    if (player_ref.is_unconscious()) {
        return;
    }

    const Zone* zone = zone_of(player_ref);
    if (zone == nullptr) {
        return;
    }

    TilePos tile{0, 0};
    if (!target_tile(*zone, player_ref, tile)) {
        return;
    }

    switch (player_ref.get_current_tool()) {
        case ItemType::HOE:
            till_tile(player_ref, *zone, tile);
            break;

        case ItemType::WATERING_CAN:
            water_tile(player_ref, *zone, tile);
            break;

        // Las cuatro semillas hacen lo mismo: lo que cambia es que se planta,
        // y eso lo resuelve la tabla.
        case ItemType::STRAWBERRY_SEED:
        case ItemType::POTATO_SEED:
        case ItemType::GREEN_ONION_SEED:
        case ItemType::PUMPKIN_SEED:
            plant_seed(player_ref, *zone, tile, crop_from_seed(player_ref.get_current_tool()));
            break;

        // TODO: placeholders hasta que existan las piedras de la mazmorra y
        // los enemigos. No cobran energia ni tocan el mundo: solo avisan por
        // consola que la accion llego hasta aca.
        case ItemType::PICKAXE:
            std::cout << "Jugador " << player_ref.get_id() << " pica la celda (" << tile.x << ", "
                      << tile.y << ")\n";
            break;

        case ItemType::SWORD:
            std::cout << "Jugador " << player_ref.get_id() << " ataca hacia la celda (" << tile.x
                      << ", " << tile.y << ")\n";
            break;

        // Lo que queda del ItemType no son herramientas (minerales, leche,
        // huevos): usarlos no hace nada.
        default:
            break;
    }
}

void World::till_tile(Player& player_ref, const Zone& zone, TilePos tile) {
    // La granja es el unico sitio donde se puede tratar el suelo.
    if (zone.type() != ZoneType::FARM) {
        return;
    }

    // No se ara sobre el agua, un arbol ni una pared.
    if (zone.is_solid_at(tile.x, tile.y)) {
        return;
    }

    // Arar dos veces la misma celda no hace nada, y sobre todo no se cobra.
    if (farm.is_tilled(tile)) {
        return;
    }

    farm.till(tile);
    // La energia se cobra al final y solo si la accion se hizo.
    player_ref.spend_energy(config.player.tool_energy_cost);

    std::cout << "Jugador " << player_ref.get_id() << " ara la celda (" << tile.x << ", " << tile.y
              << ")\n";
}

void World::water_tile(Player& player_ref, const Zone& zone, TilePos tile) {
    if (zone.type() != ZoneType::FARM) {
        return;
    }

    // Regar el pasto no existe: solo se riega tierra tratada. Y una celda
    // tratada nunca es solida, asi que no hace falta chequearlo aparte.
    if (!farm.is_tilled(tile)) {
        return;
    }

    // Si le hace falta el agua lo decide la celda: con algo plantado pide un
    // riego por ventana del dia, y sin nada plantado le alcanza con uno. Si no
    // hacia falta no se toco nada, y sobre todo no se cobra.
    if (!farm.water(tile, clock.elapsed())) {
        return;
    }

    player_ref.spend_energy(config.player.tool_energy_cost);

    // Regar tierra arada sin nada plantado es valido, asi que el mensaje
    // cambia segun si hay algo creciendo ahi.
    const CropType planted = farm.crop_at(tile);
    if (planted == CropType::NONE) {
        std::cout << "Jugador " << player_ref.get_id() << " riega la celda vacia (" << tile.x
                  << ", " << tile.y << ")\n";
    } else {
        std::cout << "Jugador " << player_ref.get_id() << " riega la " << crop_name(planted)
                  << " de la celda (" << tile.x << ", " << tile.y << ")\n";
    }
}


void World::plant_seed(Player& player_ref, const Zone& zone, TilePos tile, CropType crop) {
    if (zone.type() != ZoneType::FARM) {
        return;
    }

    // Sin tierra tratada no se planta: lo dice el enunciado. Y una celda
    // tratada nunca es solida, asi que no hace falta chequearlo aparte.
    if (!farm.is_tilled(tile)) {
        return;
    }

    // No se planta encima de lo que ya esta creciendo.
    if (farm.crop_at(tile) != CropType::NONE) {
        return;
    }

    // Semilla que no esta en la tabla: no deberia llegar desde el switch, pero
    // si llega no se gasta nada.
    if (crop_data(crop) == nullptr) {
        return;
    }

    farm.plant(tile, crop);
    player_ref.consume_equipped();
    player_ref.spend_energy(config.player.tool_energy_cost);

    std::cout << "Jugador " << player_ref.get_id() << " planta " << crop_name(crop)
              << " en la celda (" << tile.x << ", " << tile.y << ")\n";
}

bool World::target_tile(const Zone& zone, const Player& player_ref, TilePos& tile) const {
    const Position player_pos = player_ref.position();
    const Direction player_facing = player_ref.get_body().facing;

    tile.x = tile_coord(player_pos.x);
    tile.y = tile_coord(player_pos.y);

    if (tile.x == UINT16_MAX || tile.y == UINT16_MAX) {
        return false;
    }

    switch (player_facing) {
        case Direction::UP:
            tile.y -= 1;
            break;
        case Direction::DOWN:
            tile.y += 1;
            break;
        case Direction::LEFT:
            tile.x -= 1;
            break;
        case Direction::RIGHT:
            tile.x += 1;
            break;
        case Direction::NONE:
            return false;
    }

    if (!zone.in_bounds(tile.x, tile.y)) {
        return false;
    }

    return true;
}

void World::fill_snapshot(WorldSnapshot& out) const {
    out.players.reserve(players.size());
    for (const auto& [id, current_player]: players) {
        out.players.push_back(current_player.to_snapshot());
    }

    // Los surcos de la granja. is_tilled va siempre en true: estar en la Farm
    // es estar arado, no hay entradas de tierra sin tratar.
    const std::map<TilePos, SoilTile>& soil = farm.soil();
    out.modified_tiles.reserve(soil.size());
    for (const auto& [tile, plot]: soil) {
        out.modified_tiles.push_back(TileCropSnapshot{
                .tile_x = tile.x,
                .tile_y = tile.y,
                .crop_type = plot.crop,
                .growth_percent = plot.growth_percent(crop_data(plot.crop)),
                .is_tilled = true,
                .is_watered = plot.is_watered(),
        });
    }
}

#include "world.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <utility>
#include <vector>

#include "farm/crop.h"
#include "map/entity_spawn.h"
#include "utils/interaction.h"
#include "utils/tile_pos.h"

const Position DEFAULT_SPAWN_POSITION(1.0f, 1.0f);

// TEMPORAL: sin el mercado de Pierre no hay forma de conseguir semillas, asi
// que todos arrancan con unas cuantas de cada tipo para poder probar la
// plantacion. Esto sale cuando exista la compra.
constexpr uint8_t STARTING_SEEDS_PER_CROP = 5;

World::World(Map world_map, GameConfig game_config):
        world_map(std::move(world_map)),
        config(std::move(game_config)),
        farm(),
        town(config.economy, farm),
        clock(config.time.day_speed),
        players() {}

bool World::add_player_from_save(uint32_t id, const PlayerSave& save) {
    if (players.contains(id) || players.has_name(save.name)) {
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

    players.add(std::move(player));
    return true;
}

std::vector<PlayerSave> World::save_players() const { return players.to_saves(); }

std::vector<FarmTileSave> World::save_farm() const { return farm.to_save(); }

void World::restore_farm(const std::vector<FarmTileSave>& tiles) { farm.restore(tiles); }

std::vector<AnimalSave> World::save_animals() const { return farm.animals_to_save(); }

void World::restore_animals(const std::vector<AnimalSave>& animals) {
    farm.restore_animals(animals);
}

bool World::set_map(const Map& new_map) {
    if (!players.empty()) {
        return false;
    }

    world_map = new_map;
    return true;
}

bool World::add_player(uint32_t id, const std::string& name, PlayerAppearance appearance,
                       std::string token_hash) {
    if (players.contains(id)) {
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
    players.add(std::move(new_player));
    return true;
}

void World::remove_player(uint32_t id) { players.remove(id); }

bool World::has_player(uint32_t id) const { return players.contains(id); }

bool World::has_player_name(const std::string& name) const { return players.has_name(name); }

std::optional<uint32_t> World::player_id_by_name(const std::string& name) const {
    return players.id_by_name(name);
}

std::size_t World::player_count() const { return players.size(); }

const Player* World::player(uint32_t id) const { return players.find(id); }

const EntitySpawn* World::find_npc_in_reach(uint32_t player_id, const std::string& label,
                                            float reach) const {
    const Player* player = players.find(player_id);
    if (player == nullptr) {
        return nullptr;
    }

    const Zone* zone = world_map.find_zone(player->zone_id());
    if (zone == nullptr) {
        return nullptr;
    }

    const EntitySpawn* npc = zone->find_entity_by_label(EntityKind::NPC, label);
    if (npc == nullptr) {
        return nullptr;
    }

    const Position player_pos = player->position();
    const float dx = player_pos.x - npc->x;
    const float dy = player_pos.y - npc->y;
    const float square_distance = (dx * dx) + (dy * dy);
    const float square_reach = reach * reach;

    if (square_distance <= square_reach) {
        return npc;
    }

    return nullptr;
}

void World::set_player_health(uint32_t id, uint16_t amount) {
    Player* target = players.find(id);
    if (target != nullptr) {
        target->set_health(amount);
    }
}

void World::set_player_energy(uint32_t id, uint16_t amount) {
    Player* target = players.find(id);
    if (target != nullptr) {
        target->set_energy(amount);
    }
}

void World::add_player_gold(uint32_t id, uint32_t amount) {
    Player* target = players.find(id);
    if (target != nullptr) {
        target->add_gold(amount);
    }
}

void World::remove_player_gold(uint32_t id, uint32_t amount) {
    Player* target = players.find(id);
    if (target != nullptr) {
        target->remove_gold(amount);
    }
}

void World::water_all_farm() { farm.water_all(); }

const Farm& World::get_farm() const { return farm; }

Player* World::player(uint32_t id) { return players.find(id); }

Merchant* World::find_merchant(const std::string& name) { return town.find_merchant(name); }

void World::apply_move_input(uint32_t id, const MoveInput& input) {
    Player* target = players.find(id);
    if (target == nullptr) {
        return;
    }
    target->set_move_input(input);
}

void World::apply_action(uint32_t id, const Action& action) {
    Player* target = players.find(id);
    if (target == nullptr) {
        return;
    }
    Player& actor = *target;

    switch (action.type) {
        case ActionType::SELECT_SLOT:
            // No toca el mundo ni cuesta energia: no pasa por ningun guard.
            actor.select_slot(action.item_slot);
            break;

        case ActionType::USE_TOOL:
            use_tool(actor);
            break;

        case ActionType::INTERACT: {
            const Zone* zone = zone_of(actor);
            if (zone != nullptr) {
                animal_system.collect(farm, actor, *zone, config.player.animal_energy_cost);
            }
            break;
        }

        case ActionType::GIVE_GIFT:
            // TODO: necesita el guard (consciente, no ocupado, al alcance).
            // Por ahora se descarta.
            break;
    }
}

bool World::update(float delta_seconds) {
    // El reloj se detiene solo al llegar a las 2:00. Terminar el dia no es
    // decision del World: el enunciado pide el Ok de todos los jugadores
    // conectados, asi que esto solo avisa y el game loop resuelve.
    const bool day_ended = clock.advance(delta_seconds);

    for (auto& [id, current_player]: players.all()) {
        current_player.update_action(delta_seconds);

        const Zone* zone = zone_of(current_player);
        if (zone == nullptr) {
            continue;
        }
        movement_system.move_player(*zone, current_player,
                                    current_player.next_position(delta_seconds), players);
        portal_manager.check_portal(current_player, world_map);
    }

    return day_ended;
}

uint16_t World::game_time_minutes() const { return clock.minute_of_day(); }

uint8_t World::current_day() const { return clock.day(); }

bool World::is_day_ending() const { return clock.is_day_over(); }

AnimalDayReport World::advance_day() {
    clock.start_new_day();

    // El enunciado distingue dos despertares: a tope el que llego a su cama
    // antes de las 2:00, a la mitad el que no llego o cayo inconsciente.
    // Todavia no hay cabaña ni cama, asi que por ahora todos caen en el
    // segundo caso.
    for (auto& [id, player]: players.all()) {
        player.restore_half();
    }

    const AnimalDayReport report = farm.advance_animals_day();

    // TODO: aca van a colgar el crecimiento de los cultivos y el reseteo del
    // riego diario, y el restore_full de los que si durmieron en su cama.
    return report;
}

const Zone* World::zone_of(const Player& player_ref) const {
    return world_map.find_zone(player_ref.zone_id());
}

Position World::spawn_point_in(const Zone& zone) const {
    const EntitySpawn* spawn = zone.find_entity(EntityKind::SPAWN_POINT);
    if (spawn == nullptr) {
        return DEFAULT_SPAWN_POSITION;
    }
    return Position(spawn->x, spawn->y);
}

std::optional<PlayerAction> World::action_for_item(ItemType type) const {
    constexpr std::array<std::pair<ItemType, PlayerAction>, 8> OPTIONS = {{
            {ItemType::PICKAXE, PlayerAction::USE_TOOL},
            {ItemType::WATERING_CAN, PlayerAction::USE_TOOL},
            {ItemType::HOE, PlayerAction::USE_TOOL},
            {ItemType::SWORD, PlayerAction::USE_TOOL},
            {ItemType::STRAWBERRY_SEED, PlayerAction::USE_TOOL},
            {ItemType::POTATO_SEED, PlayerAction::USE_TOOL},
            {ItemType::GREEN_ONION_SEED, PlayerAction::USE_TOOL},
            {ItemType::PUMPKIN_SEED, PlayerAction::USE_TOOL},
    }};

    const auto option = std::find_if(OPTIONS.begin(), OPTIONS.end(), [type](const auto& candidate) {
        return candidate.first == type;
    });
    if (option == OPTIONS.end()) {
        return std::nullopt;
    }
    return option->second;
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
    if (!interaction::target_tile(*zone, player_ref, tile)) {
        return;
    }

    constexpr float TOOL_ACTION_DURATION_SECONDS = 0.30f;
    if (const std::optional<PlayerAction> action = action_for_item(player_ref.get_current_tool())) {
        player_ref.start_action(*action, TOOL_ACTION_DURATION_SECONDS);
    }

    switch (player_ref.get_current_tool()) {
        case ItemType::HOE:
            farming_system.till(farm, player_ref, *zone, tile, config.player.tool_energy_cost);
            break;

        case ItemType::WATERING_CAN:
            farming_system.water(farm, player_ref, *zone, tile, config.player.tool_energy_cost);
            break;

        // Las cuatro semillas hacen lo mismo: lo que cambia es que se planta,
        // y eso lo resuelve la tabla.
        case ItemType::STRAWBERRY_SEED:
        case ItemType::POTATO_SEED:
        case ItemType::GREEN_ONION_SEED:
        case ItemType::PUMPKIN_SEED:
            farming_system.plant(farm, player_ref, *zone, tile,
                                 crop_from_seed(player_ref.get_current_tool()),
                                 config.player.tool_energy_cost);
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

void World::fill_snapshot(WorldSnapshot& out) const {
    players.fill_snapshot(out);

    // Los surcos de la granja. is_tilled va siempre en true: estar en la Farm
    // es estar arado, no hay entradas de tierra sin tratar.
    const std::map<TilePos, SoilTile>& soil = farm.soil();
    out.modified_tiles.reserve(soil.size());
    for (const auto& [tile, plot]: soil) {
        out.modified_tiles.push_back(TileCropSnapshot{
                .tile_x = tile.x,
                .tile_y = tile.y,
                .crop_type = plot.crop,
                .growth_stage = plot.growth_stage,
                .is_tilled = true,
                .is_watered = plot.is_watered,
        });
    }
}

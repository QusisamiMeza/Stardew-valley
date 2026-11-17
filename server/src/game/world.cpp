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

#include "game_limits.h"

const Position DEFAULT_SPAWN_POSITION(1.0f, 1.0f);

// TEMPORAL: sin el mercado de Pierre no hay forma de conseguir semillas, asi
// que todos arrancan con unas cuantas de cada tipo para poder probar la
// plantacion. Esto sale cuando exista la compra.
constexpr uint8_t STARTING_SEEDS_PER_CROP = 5;

// TEMPORAL: sin Robin no hay forma de conseguir un cofre, asi que todos
// arrancan con uno para poder probar colocarlo, guardar y sacar.
const uint8_t STARTING_CHESTS = 1;

World::World(Map world_map, GameConfig game_config):
        world_map(std::move(world_map)),
        config(std::move(game_config)),
        farm(),
        town(config.economy, farm),
        dungeon(),
        clock(config.time.day_speed),
        players(),
        action_handlers(),
        interaction_handlers(),
        bed_manager() {
    const Zone* house_zone = nullptr;
    for (const Zone& zone: this->world_map.zones()) {
        if (zone.type() == ZoneType::BARN) {
            farm.configure_barn_zone(zone);
        } else if (zone.type() == ZoneType::HOUSE) {
            house_zone = &zone;
        }
    }
    bed_manager.initialize(house_zone);
    dungeon.initialize(this->world_map);
    register_action_handlers();
}

bool World::add_player_from_save(uint32_t id, const PlayerSave& save) {
    if (players.contains(id) || players.has_name(save.name)) {
        return false;
    }

    std::optional<uint16_t> bed_slot = save.bed_slot;
    if (bed_slot.has_value()) {
        bed_manager.register_bed_assignment(*bed_slot, save.name);
    } else {
        bed_slot = bed_manager.assign_bed(save.name);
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

    bool pos_invalid = !target_zone->contains(target_pos.x, target_pos.y);
    if (!pos_invalid) {
        const auto tile_x = static_cast<uint16_t>(std::floor(target_pos.x));
        const auto tile_y = static_cast<uint16_t>(std::floor(target_pos.y));
        pos_invalid = target_zone->is_solid_at(tile_x, tile_y);
    }

    if (pos_invalid) {
        if (target_zone->type() == ZoneType::HOUSE) {
            if (bed_slot.has_value()) {
                target_pos = bed_manager.get_wake_position(*bed_slot);
            }
        } else {
            const Zone* farm_zone = world_map.farm_zone();
            if (farm_zone != nullptr) {
                target_zone = farm_zone;
                target_pos = spawn_point_in(*farm_zone);
            }
        }
    }

    Player player(id, save.name, save.appearance, target_zone->id(), target_pos, config.player);
    player.restore_from_save(save);
    player.set_bed_slot(bed_slot);

    const bool was_unconscious = player.is_unconscious();
    if (was_unconscious) {
        player.restore_half();
    }

    const Zone* house_zone = was_unconscious ? find_house_zone() : nullptr;
    if (house_zone != nullptr) {
        wake_player_in_house(player, *house_zone, bed_slot);
    } else {
        player.set_position(target_pos);
        player.set_zone_id(target_zone->id());
        player.set_portal_latched(true);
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
    const Zone* house_zone = nullptr;
    for (const Zone& zone: world_map.zones()) {
        if (zone.type() == ZoneType::BARN) {
            farm.configure_barn_zone(zone);
        } else if (zone.type() == ZoneType::HOUSE) {
            house_zone = &zone;
        }
    }
    bed_manager.initialize(house_zone);
    return true;
}

bool World::add_player(uint32_t id, const std::string& name, PlayerAppearance appearance,
                       std::string username) {
    if (players.contains(id)) {
        return false;
    }

    const Zone* spawn_zone = world_map.farm_zone();
    if (spawn_zone == nullptr) {
        return false;
    }

    const Position spawn = spawn_point_in(*spawn_zone);
    const std::optional<uint16_t> bed_slot = bed_manager.assign_bed(name);
    const uint16_t spawn_zone_id = spawn_zone->id();
    Player new_player = Player(id, name, appearance, spawn_zone_id, spawn, config.player);
    new_player.set_bed_slot(bed_slot);
    new_player.set_username(std::move(username));
    // añadir sus herramientas por default;
    for (ItemType tool: STARTING_TOOLS) {
        new_player.add_item(tool, 1);
    }
    // Sale de la tabla para que no haya una segunda lista de semillas que se
    // desincronice.
    for (const CropData& crop: all_crops()) {
        new_player.add_item(crop.seed, STARTING_SEEDS_PER_CROP);
    }
    // Va despues de herramientas y semillas, asi ocupa el ultimo slot libre.
    // Con esto el inventario arranca lleno (9 de 9): otra razon por la que
    // las semillas y el cofre iniciales son temporales.
    // DESCOMENTAR ESTA LINEA PARA PROBAR
    // new_player.add_item(ItemType::CHEST, STARTING_CHESTS);

    new_player.add_gold(rng.roll(101));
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

bool World::are_players_in_reach(uint32_t player_a_id, uint32_t player_b_id, float reach) const {
    const Player* player_a = players.find(player_a_id);
    if (player_a == nullptr) {
        return false;
    }

    const Player* player_b = players.find(player_b_id);
    if (player_b == nullptr) {
        return false;
    }

    if (player_a->zone_id() != player_b->zone_id()) {
        return false;
    }

    const Position pos_a = player_a->position();
    const Position pos_b = player_b->position();
    const float dx = pos_a.x - pos_b.x;
    const float dy = pos_a.y - pos_b.y;
    const float square_distance = (dx * dx) + (dy * dy);
    const float square_reach = reach * reach;

    return square_distance <= square_reach;
}

const EntitySpawn* World::find_closest_npc_in_reach(const Player& player, const Zone& zone,
                                                    float reach) const {
    const Position player_pos = player.position();
    const float square_reach = reach * reach;
    const EntitySpawn* closest_npc = nullptr;
    float closest_square_distance = square_reach + 1.0f;

    for (const auto& entity: zone.entities()) {
        if (entity.kind != EntityKind::NPC) {
            continue;
        }

        const float dx = player_pos.x - entity.x;
        const float dy = player_pos.y - entity.y;
        const float square_distance = (dx * dx) + (dy * dy);

        if (square_distance <= square_reach && square_distance < closest_square_distance) {
            closest_square_distance = square_distance;
            closest_npc = &entity;
        }
    }

    return closest_npc;
}

Merchant* World::find_merchant_in_reach(uint32_t player_id, float reach) {
    const Player* player_ptr = players.find(player_id);
    if (player_ptr == nullptr) {
        return nullptr;
    }

    const Zone* zone = world_map.find_zone(player_ptr->zone_id());
    if (zone == nullptr) {
        return nullptr;
    }

    const EntitySpawn* npc = find_closest_npc_in_reach(*player_ptr, *zone, reach);
    if (npc == nullptr) {
        return nullptr;
    }

    return town.find_merchant(npc->label);
}

bool World::is_interaction_in_reach(uint32_t player_id, float target_x, float target_y,
                                    float reach) const {
    const Player* player_ptr = players.find(player_id);
    if (player_ptr == nullptr) {
        return false;
    }

    const Zone* zone = world_map.find_zone(player_ptr->zone_id());
    if (zone == nullptr) {
        return false;
    }

    return interaction::requested_tile(*zone, *player_ptr, target_x, target_y, reach).has_value();
}

Merchant* World::find_merchant_at(uint32_t player_id, float target_x, float target_y, float reach) {
    const Player* player_ptr = players.find(player_id);
    if (player_ptr == nullptr) {
        return nullptr;
    }

    const Zone* zone = world_map.find_zone(player_ptr->zone_id());
    if (zone == nullptr) {
        return nullptr;
    }

    // Validar que el tile clickeado este dentro de la zona y del radio.
    const std::optional<TilePos> tile =
            interaction::requested_tile(*zone, *player_ptr, target_x, target_y, reach);
    if (!tile) {
        return nullptr;
    }

    // Buscar un NPC exactamente en ese tile, no el mas cercano.
    const EntitySpawn* npc = zone->find_entity_at(EntityKind::NPC, tile->x, tile->y);
    if (npc == nullptr) {
        return nullptr;
    }

    return town.find_merchant(npc->label);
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

Farm& World::get_farm() { return farm; }

const Dungeon& World::get_dungeon() const { return dungeon; }

Dungeon& World::get_dungeon() { return dungeon; }

const Map& World::get_map() const { return world_map; }

Map& World::get_map() { return world_map; }

Town& World::get_town() { return town; }

const Town& World::get_town() const { return town; }

PlayerRegistry& World::get_players() { return players; }

const PlayerRegistry& World::get_players() const { return players; }

CommunityRewardContext World::create_reward_context() {
    return CommunityRewardContext{players, farm, town};
}

void World::complete_bundle(BundleType type) {
    CommunityRewardContext context = create_reward_context();
    town.get_community_center().complete_bundle(type, context);
}

void World::complete_all_bundles() {
    CommunityRewardContext context = create_reward_context();
    town.get_community_center().complete_all_bundles(context);
}

Player* World::player(uint32_t id) { return players.find(id); }

Merchant* World::find_merchant(const std::string& name) { return town.find_merchant(name); }

void World::apply_move_input(uint32_t id, const MoveInput& input) {
    Player* target = players.find(id);
    if (target == nullptr) {
        return;
    }
    target->set_move_input(input);
}

void World::register_action_handlers() {
    action_handlers[ActionType::SELECT_SLOT] = &World::handle_select_slot;
    action_handlers[ActionType::USE_TOOL] = &World::handle_use_tool_action;
    action_handlers[ActionType::INTERACT] = &World::handle_interact_action;
    action_handlers[ActionType::GIVE_GIFT] = &World::handle_give_gift_action;
    action_handlers[ActionType::DEPOSIT_ITEM] = &World::handle_deposit_item;
    action_handlers[ActionType::WITHDRAW_ITEM] = &World::handle_withdraw_item;

    interaction_handlers[ZoneType::FARM] = &World::interact_in_farm;
    interaction_handlers[ZoneType::BARN] = &World::interact_in_barn;
    interaction_handlers[ZoneType::DUNGEON] = &World::interact_in_dungeon;
}

void World::apply_action(uint32_t id, const Action& action) {
    Player* target = players.find(id);
    if (target == nullptr) {
        return;
    }

    const auto it = action_handlers.find(action.type);
    if (it != action_handlers.end()) {
        (this->*(it->second))(*target, action);
    }
}

void World::handle_select_slot(Player& actor, const Action& action) {
    actor.select_slot(action.item_slot);
}

void World::handle_use_tool_action(Player& actor, const Action& action) {
    const Zone* zone = zone_of(actor);
    if (zone == nullptr) {
        return;
    }

    const std::optional<TilePos> tile = interaction::requested_tile(
            *zone, actor, action.target_x, action.target_y, INTERACTION_REACH);
    if (!tile.has_value()) {
        return;
    }

    use_tool(actor, *zone, *tile);
}

void World::handle_interact_action(Player& actor, const Action& action) {
    if (actor.is_unconscious() || actor.is_action_in_progress()) {
        return;
    }

    const Zone* zone = zone_of(actor);
    if (zone == nullptr) {
        return;
    }

    const auto it = interaction_handlers.find(zone->type());
    if (it != interaction_handlers.end()) {
        (this->*(it->second))(actor, *zone, action);
    }
}

void World::handle_give_gift_action(Player& /*actor*/, const Action& /*action*/) {
    // TODO: necesita el guard (consciente, no ocupado, al alcance). Por ahora se descarta.
}

std::optional<ChestContents> World::chest_contents_for(uint32_t player_id, float target_x,
                                                       float target_y) const {
    const Player* actor = players.find(player_id);
    if (actor == nullptr) {
        return std::nullopt;
    }

    const std::optional<TilePos> tile = chest_action_tile(*actor, target_x, target_y);
    if (!tile.has_value()) {
        return std::nullopt;
    }

    const Chest* chest = farm.chest_at(*tile);
    if (chest == nullptr) {
        return std::nullopt;
    }

    return ChestContents{
            .tile_x = tile->x,
            .tile_y = tile->y,
            .slots = chest->get_items().all(),
    };
}

std::optional<TilePos> World::chest_action_tile(const Player& actor, float target_x,
                                                float target_y) const {
    if (actor.is_unconscious() || actor.is_action_in_progress()) {
        return std::nullopt;
    }

    const Zone* zone = zone_of(actor);
    if (zone == nullptr || zone->type() != ZoneType::HOUSE) {
        return std::nullopt;
    }

    return interaction::requested_tile(*zone, actor, target_x, target_y, INTERACTION_REACH);
}

void World::handle_deposit_item(Player& actor, const Action& action) {
    const std::optional<TilePos> tile = chest_action_tile(actor, action.target_x, action.target_y);
    if (!tile.has_value()) {
        return;
    }

    chest_system.deposit(farm, actor, *zone_of(actor), *tile, action.item_slot);
}

void World::handle_withdraw_item(Player& actor, const Action& action) {
    const std::optional<TilePos> tile = chest_action_tile(actor, action.target_x, action.target_y);
    if (!tile.has_value()) {
        return;
    }

    chest_system.withdraw(farm, actor, *zone_of(actor), *tile, action.item_slot);
}

void World::interact_in_farm(Player& actor, const Zone& zone, const Action& action) {
    const auto tile = interaction::requested_tile(zone, actor, action.target_x, action.target_y,
                                                  INTERACTION_REACH);
    if (!tile.has_value()) {
        return;
    }

    if (farm.is_ready_to_harvest(*tile)) {
        farming_system.harvest(farm, actor, zone, *tile, config.player.tool_energy_cost, rng);
        return;
    }

    if (const EntitySpawn* npc = zone.find_entity_at(EntityKind::NPC, tile->x, tile->y)) {
        std::cout << "Jugador " << actor.get_id() << " le habla a " << npc->label << "\n";
        return;
    }
}

void World::interact_in_barn(Player& actor, const Zone& zone, const Action& action) {
    const auto tile = interaction::requested_tile(zone, actor, action.target_x, action.target_y,
                                                  INTERACTION_REACH);
    if (!tile.has_value()) {
        return;
    }

    if (farm.animal_at(zone.id(), *tile) != nullptr) {
        animal_system.collect_one(farm, actor, zone, *tile, config.player.animal_energy_cost);
        return;
    }
}

void World::interact_in_dungeon(Player& actor, const Zone& zone, const Action& action) {
    const std::optional<TilePos> tile = interaction::requested_tile(
            zone, actor, action.target_x, action.target_y, INTERACTION_REACH);
    if (!tile.has_value()) {
        return;
    }

    dungeon.handle_interaction(actor, zone, *tile);
}

std::vector<const Body*> World::collect_obstacles() const {
    std::vector<const Body*> obstacles;
    players.collect_bodies(obstacles);
    dungeon.collect_bodies(obstacles);
    farm.collect_bodies(obstacles);
    return obstacles;
}

WorldUpdateResult World::update(float delta_seconds) {
    // El reloj se detiene solo al llegar a las 2:00. Terminar el dia no es
    // decision del World: el enunciado pide el Ok de todos los jugadores
    // conectados, asi que esto solo avisa y el game loop resuelve.
    WorldUpdateResult result;
    result.day_ended = clock.advance(delta_seconds);

    for (auto& [id, current_player]: players.all()) {
        // Si el trigger de herramienta disparó, aplicar el efecto al mundo.
        if (const auto pending = current_player.update_action(delta_seconds)) {
            if (apply_tool_use(current_player, *pending)) {
                result.inventory_changed_players.push_back(id);
            }
        }
    }

    // Obstaculos del tick: los cuerpos de todos los jugadores y enemigos
    std::vector<const Body*> obstacles = collect_obstacles();
    std::vector<Zone*> zones_to_reset;

    for (auto& [id, current_player]: players.all()) {
        const Zone* zone = zone_of(current_player);
        if (zone == nullptr) {
            continue;
        }
        current_player.refresh_facing();
        movement_system.move(*zone, current_player.get_body(),
                             current_player.next_position(delta_seconds), obstacles);
        const uint16_t current_zone = current_player.zone_id();
        portal_manager.check_portal(current_player, world_map);
        const uint16_t new_zone_id = current_player.zone_id();

        if (current_zone != new_zone_id) {
            check_skull_survival(current_player, current_zone);
            if (is_only_player_in_zone(current_player.get_id(), new_zone_id)) {
                Zone* dest_zone = world_map.find_zone(new_zone_id);
                if (dest_zone != nullptr && dest_zone->type() == ZoneType::DUNGEON) {
                    zones_to_reset.push_back(dest_zone);
                }
            }
        }
    }

    if (!zones_to_reset.empty()) {
        for (Zone* dest_zone: zones_to_reset) {
            dungeon.reset_room(*dest_zone, world_map);
        }

        obstacles = collect_obstacles();
    }

    dungeon.update(delta_seconds, world_map, players, obstacles, movement_system,
                   players.occupied_zones());

    return result;
}

uint16_t World::game_time_minutes() const { return clock.minute_of_day(); }

uint8_t World::current_day() const { return clock.day(); }

bool World::is_day_ending() const { return clock.is_day_over(); }

WorldDayReport World::advance_day() {
    clock.start_new_day();

    const Zone* house_zone = find_house_zone();

    for (auto& [id, player]: players.all()) {
        const std::optional<uint16_t> bed_slot = player.get_bed_slot();
        TilePos bed_tile(5, 2);
        if (bed_slot.has_value()) {
            bed_tile = bed_manager.get_bed_tile(*bed_slot);
        }
        const Position player_pos = player.position();
        const TilePos player_tile(tile_coord(player_pos.x), tile_coord(player_pos.y));

        const bool is_in_house = (house_zone != nullptr && player.zone_id() == house_zone->id());
        const bool is_on_bed = (is_in_house && bed_slot.has_value() && player_tile == bed_tile);

        if (!player.is_unconscious() && is_on_bed) {
            player.restore_full();
        } else {
            player.restore_half();
        }

        if (house_zone != nullptr) {
            wake_player_in_house(player, *house_zone, bed_slot);
        }
    }

    WorldDayReport report;
    report.animals = farm.advance_animals_day();

    farm.advance_day();
    dungeon.advance_day(world_map);
    town.advance_day();

    return report;
}

const Zone* World::zone_of(const Player& player_ref) const {
    return world_map.find_zone(player_ref.zone_id());
}

const Zone* World::find_house_zone() const {
    for (const Zone& zone: world_map.zones()) {
        if (zone.type() == ZoneType::HOUSE) {
            return &zone;
        }
    }
    return nullptr;
}

void World::wake_player_in_house(Player& player_ref, const Zone& house_zone,
                                 std::optional<uint16_t> bed_slot) {
    Position wake_position(5.5f, 3.5f);
    if (bed_slot.has_value()) {
        wake_position = bed_manager.get_wake_position(*bed_slot);
    }

    player_ref.set_zone_id(house_zone.id());
    player_ref.set_position(wake_position);
    player_ref.set_move_input(MoveInput{0, 0});
    player_ref.set_portal_latched(true);
}

Position World::spawn_point_in(const Zone& zone) const {
    const EntitySpawn* spawn = zone.find_entity(EntityKind::SPAWN_POINT);
    if (spawn == nullptr) {
        return DEFAULT_SPAWN_POSITION;
    }
    return Position(spawn->x, spawn->y);
}

// Asume que el player con ese id esta en zone
bool World::is_only_player_in_zone(uint32_t player_id, uint16_t zone_id) const {
    for (const auto& [id, player]: players.all()) {
        if (id != player_id && player.zone_id() == zone_id) {
            return false;
        }
    }
    return true;
}

std::optional<World::ToolOption> World::tool_option_for(ItemType type) const {
    // Tabla declarada como static constexpr para que viva en el segmento de
    // datos de solo lectura y no se reconstruya en cada llamada. No es
    // estado mutable del objeto: es equivalente a una constante global con
    // alcance de función.
    static constexpr std::array<ToolOption, 9> TABLE = {{
            {ItemType::HOE, PlayerAction::USE_TOOL, &World::till_tile, false},
            {ItemType::WATERING_CAN, PlayerAction::USE_TOOL, &World::water_tile, false},
            // Picar mineral lo anade al inventario
            {ItemType::PICKAXE, PlayerAction::USE_TOOL, &World::swing_pickaxe, true},
            // Puede anadir plata de los enemigos al inventario
            {ItemType::SWORD, PlayerAction::USE_TOOL, &World::swing_sword, true},
            {ItemType::STRAWBERRY_SEED, PlayerAction::USE_TOOL, &World::plant_seed, true},
            {ItemType::POTATO_SEED, PlayerAction::USE_TOOL, &World::plant_seed, true},
            {ItemType::GREEN_ONION_SEED, PlayerAction::USE_TOOL, &World::plant_seed, true},
            {ItemType::PUMPKIN_SEED, PlayerAction::USE_TOOL, &World::plant_seed, true},
            // Colocar el cofre lo saca del inventario
            {ItemType::CHEST, PlayerAction::USE_TOOL, &World::place_chest, true},
    }};

    const auto it = std::find_if(TABLE.begin(), TABLE.end(),
                                 [type](const ToolOption& o) { return o.item == type; });
    return it == TABLE.end() ? std::nullopt : std::optional{*it};
}

void World::use_tool(Player& player_ref, const Zone& zone, TilePos tile) {
    // Un jugador inconsciente no actua: su dia termino.
    if (player_ref.is_unconscious()) {
        return;
    }
    // Si ya hay una accion en curso, el USE_TOOL se ignora.
    if (player_ref.is_action_in_progress()) {
        return;
    }

    // Girarse hacia la celda clickeada. Va despues del guard de accion en curso
    // para no rotar el sprite en medio del golpe, y antes de buscar la
    // herramienta porque mirar no depende de tener algo util en la mano.
    if (const auto dir = interaction::facing_towards(player_ref.position(), tile)) {
        player_ref.set_facing(*dir);
    }

    const std::optional<ToolOption> option = tool_option_for(player_ref.get_current_tool());
    if (!option) {
        return;
    }

    // Arrancar la animación y agendar el efecto diferido a la mitad.
    player_ref.start_action(option->action, TOOL_ACTION_DURATION_SECONDS);
    player_ref.schedule_tool_use(PendingToolUse{option->item, tile, zone.id()},
                                 TOOL_ACTION_DURATION_SECONDS * TOOL_ACTION_TRIGGER_RATIO);
}

bool World::apply_tool_use(Player& player_ref, const PendingToolUse& use) {
    if (player_ref.is_unconscious()) {
        return false;
    }

    const Zone* zone = world_map.find_zone(use.zone_id);
    if (zone == nullptr) {
        return false;
    }

    const std::optional<ToolOption> option = tool_option_for(use.tool);
    if (!option) {
        return false;
    }

    (this->*(option->handler))(player_ref, *zone, use.tile, use.tool);
    return option->changes_inventory;
}

void World::till_tile(Player& player_ref, const Zone& zone, TilePos tile, ItemType) {
    farming_system.till(farm, player_ref, zone, tile, config.player.tool_energy_cost);
}

void World::water_tile(Player& player_ref, const Zone& zone, TilePos tile, ItemType) {
    farming_system.water(farm, player_ref, zone, tile, config.player.tool_energy_cost,
                         clock.elapsed());
}

void World::plant_seed(Player& player_ref, const Zone& zone, TilePos tile, ItemType item) {
    farming_system.plant(farm, player_ref, zone, tile, crop_from_seed(item),
                         config.player.tool_energy_cost);
}

void World::swing_pickaxe(Player& player_ref, const Zone& zone, TilePos tile, ItemType) {
    if (zone.type() == ZoneType::DUNGEON) {
        Zone* mutable_zone = world_map.find_zone(zone.id());
        if (mutable_zone != nullptr) {
            dungeon.handle_pickaxe(player_ref, *mutable_zone, tile, config.player.tool_energy_cost);
        }
    }
}

void World::place_chest(Player& player_ref, const Zone& zone, TilePos tile, ItemType) {
    chest_system.place(farm, player_ref, players, zone, tile, config.player.tool_energy_cost);
}

void World::check_skull_survival(const Player& player, uint16_t previous_zone_id) {
    if (player.is_unconscious()) {
        return;
    }
    if (!dungeon.is_skull_room(previous_zone_id)) {
        return;
    }
    if (dungeon.player_took_damage_in_room(previous_zone_id, player.get_id())) {
        return;
    }
    CommunityRewardContext reward_context = create_reward_context();
    town.get_community_center().register_skull_survived(player.get_id(), reward_context);
}

void World::swing_sword(Player& player_ref, const Zone& zone, TilePos tile, ItemType) {
    if (zone.type() == ZoneType::DUNGEON) {
        const HitEnemyResult result =
                dungeon.handle_sword(player_ref, zone, tile, config.player.tool_energy_cost);
        if (result.death_event.has_value()) {
            CommunityRewardContext reward_context = create_reward_context();
            town.get_community_center().register_enemy_kill(*result.death_event, reward_context);
        }
    }
    std::cout << "Jugador " << player_ref.get_id() << " ataca hacia la celda (" << tile.x << ", "
              << tile.y << ")\n";
}

void World::fill_snapshot(WorldSnapshot& out) const {
    players.fill_snapshot(out);
    farm.fill_snapshot(out, clock.elapsed());
    dungeon.fill_snapshot(out, players.occupied_zones());
}

void World::feed_all_animals() { farm.feed_all_animals(); }

void World::advance_player_dungeon_level(uint32_t client_id, int32_t levels) {
    Player* target_player = players.find(client_id);
    if (target_player == nullptr) {
        return;
    }
    dungeon.change_level(*target_player, world_map, levels);
}

uint32_t World::donate_item(uint32_t player_id, BundleType bundle, ItemType item,
                            uint32_t quantity) {
    Player* current_player = players.find(player_id);
    if (current_player == nullptr) {
        return 0;
    }

    const Zone* current_zone = zone_of(*current_player);
    if (current_zone == nullptr || current_zone->type() != ZoneType::COMMUNITY_CENTER) {
        return 0;
    }

    if (quantity == 0) {
        return 0;
    }

    Quality min_quality = Quality::BASE;
    if (bundle == BundleType::CROPS) {
        min_quality = Quality::AMAZING;
    }

    CommunityCenter& center = town.get_community_center();
    const uint32_t accepted =
            std::min(quantity, center.remaining_item_quantity(bundle, item, min_quality));
    if (accepted == 0 || current_player->count_item(item, min_quality) < accepted) {
        return 0;
    }

    CommunityRewardContext reward_context = create_reward_context();
    const bool success = center.donate_item(bundle, item, accepted, min_quality, reward_context);
    if (!success) {
        return 0;
    }

    current_player->remove_item(item, accepted, min_quality);
    return accepted;
}

uint32_t World::donate_gold(uint32_t player_id, uint32_t amount) {
    Player* current_player = players.find(player_id);
    if (current_player == nullptr) {
        return 0;
    }

    const Zone* current_zone = zone_of(*current_player);
    if (current_zone == nullptr || current_zone->type() != ZoneType::COMMUNITY_CENTER) {
        return 0;
    }

    if (amount == 0) {
        return 0;
    }

    CommunityCenter& center = town.get_community_center();
    const uint32_t accepted = std::min(amount, center.remaining_gold());
    if (accepted == 0 || current_player->get_gold() < accepted) {
        return 0;
    }

    CommunityRewardContext reward_context = create_reward_context();
    const bool success = center.donate_gold(accepted, reward_context);
    if (!success) {
        return 0;
    }

    current_player->remove_gold(accepted);
    return accepted;
}

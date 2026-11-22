#include "world.h"

#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

#include "farm/crop.h"
#include "map/entity_spawn.h"
#include "utils/interaction.h"
#include "utils/tile_pos.h"

#include "game_limits.h"

World::World(Map world_map, GameEventLog& event_log, GameConfig game_config):
        world_map(std::move(world_map)),
        config(std::move(game_config)),
        farm(),
        town(config.economy, farm),
        dungeon(),
        clock(config.time.day_speed),
        players(),
        action_handlers(),
        interaction_handlers(),
        bed_manager(),
        event_log(event_log) {
    const Zone* house_zone = nullptr;
    for (const Zone& zone: this->world_map.zones()) {
        if (zone.type() == ZoneType::BARN) {
            farm.configure_barn_zone(zone);
        } else if (zone.type() == ZoneType::HOUSE) {
            farm.configure_house_zone(zone);
            house_zone = &zone;
        }
    }
    bed_manager.initialize(house_zone);
    farm.configure_protected_tiles(this->world_map, bed_manager);
    dungeon.initialize(this->world_map);
    register_action_handlers();
    register_tool_handlers();
}

bool World::add_player_from_save(uint32_t id, const PlayerSave& save) {
    if (!player_spawn_service.add_player_from_save(players, world_map, bed_manager, config,
                                                   player_wake_service, id, save)) {
        return false;
    }
    record_faints_of(*players.find(id));
    return true;
}

void World::record_faints_of(Player& player) {
    GameEventLog& log = event_log;
    player.on_faint([&log](const Player& fainted) {
        const Position position = fainted.position();
        log.record(GameEvent{.type = GameEventType::PLAYER_FAINTED,
                             .actor_id = fainted.get_id(),
                             .zone_id = fainted.zone_id(),
                             .tile_x = tile_coord(position.x),
                             .tile_y = tile_coord(position.y)});
    });
}

std::vector<PlayerSave> World::save_players() const { return players.to_saves(); }

std::vector<FarmTileSave> World::save_farm() const { return farm.to_save(); }

void World::restore_farm(const std::vector<FarmTileSave>& tiles) { farm.restore(tiles); }

std::vector<AnimalSave> World::save_animals() const { return farm.animals_to_save(); }

void World::restore_animals(const std::vector<AnimalSave>& animals) {
    farm.restore_animals(animals);
}

std::vector<ChestSave> World::save_chests() const { return farm.chests_to_save(); }

void World::restore_chests(const std::vector<ChestSave>& chests) {
    farm.clear_chests();
    for (const ChestSave& saved: chests) {
        const Zone* zone = world_map.find_zone(saved.zone_id);
        if (zone == nullptr) {
            continue;
        }
        const TilePos tile(saved.tile_x, saved.tile_y);
        if (!chest_system.can_place(farm, *zone, tile) || !farm.place_chest(tile, zone->id())) {
            continue;
        }
        Chest* placed = farm.chest_at(zone->id(), tile);
        if (placed == nullptr) {
            continue;
        }
        ItemContainer& items = placed->get_items();
        const std::size_t count = std::min(saved.slots.size(), items.size());
        for (std::size_t i = 0; i < count; ++i) {
            items.set_slot(i, saved.slots[i]);
        }
    }
}

std::vector<DecorationSave> World::save_decorations() const { return farm.decorations_to_save(); }

void World::restore_decorations(const std::vector<DecorationSave>& decorations) {
    farm.clear_decorations();
    for (const DecorationSave& saved: decorations) {
        const Zone* zone = world_map.find_zone(saved.zone_id);
        const DecorationData* data = decoration_by_item(saved.item);
        if (zone == nullptr || data == nullptr) {
            continue;
        }
        const TilePos anchor(saved.tile_x, saved.tile_y);
        if (!decoration_system.can_place(farm, *zone, anchor, *data)) {
            continue;
        }
        farm.place_decoration(anchor, saved.zone_id, *data);
    }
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
            farm.configure_house_zone(zone);
            house_zone = &zone;
        }
    }
    bed_manager.initialize(house_zone);
    farm.configure_protected_tiles(world_map, bed_manager);
    return true;
}

bool World::add_player(uint32_t id, const std::string& name, PlayerAppearance appearance,
                       std::string username) {
    if (!player_spawn_service.add_player(players, world_map, bed_manager, rng, config,
                                         player_wake_service, id, name, appearance,
                                         std::move(username))) {
        return false;
    }
    record_faints_of(*players.find(id));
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
    return npc_interaction_service.find_npc_in_reach(world_map, players, player_id, label, reach);
}

bool World::are_players_in_reach(uint32_t player_a_id, uint32_t player_b_id, float reach) const {
    return npc_interaction_service.are_players_in_reach(players, player_a_id, player_b_id, reach);
}

Merchant* World::find_merchant_in_reach(uint32_t player_id, float reach) {
    return npc_interaction_service.find_merchant_in_reach(world_map, players, town, player_id,
                                                          reach);
}

bool World::is_interaction_in_reach(uint32_t player_id, float target_x, float target_y,
                                    float reach) const {
    return npc_interaction_service.is_interaction_in_reach(world_map, players, player_id, target_x,
                                                           target_y, reach);
}

Merchant* World::find_merchant_at(uint32_t player_id, float target_x, float target_y, float reach) {
    return npc_interaction_service.find_merchant_at(world_map, players, town, player_id, target_x,
                                                    target_y, reach);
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
    return CommunityRewardContext{players, farm, town, event_log};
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
    if (target->is_unconscious()) {
        target->set_move_input(MoveInput{0, 0});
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

    const Chest* chest = farm.chest_at(actor->zone_id(), *tile);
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
        farming_system.harvest(farm, actor, zone, *tile, config.player.tool_energy_cost, rng,
                               event_log);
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
        animal_system.collect_one(farm, actor, zone, *tile, config.player.animal_energy_cost,
                                  event_log);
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
    WorldUpdateResult result;
    const bool clock_ended = clock.advance(delta_seconds);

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
        if (current_player.is_unconscious()) {
            current_player.set_move_input(MoveInput{0, 0});
            continue;
        }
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

    if (clock_ended || all_players_unconscious()) {
        result.day_ended = true;
    }

    return result;
}

uint16_t World::game_time_minutes() const { return clock.minute_of_day(); }

uint8_t World::current_day() const { return clock.day(); }

bool World::is_day_ending() const { return clock.is_day_over() || all_players_unconscious(); }

WorldDayReport World::advance_day() {
    clock.start_new_day();

    const Zone* house_zone = player_wake_service.find_house_zone(world_map);

    for (auto& player_entry: players.all()) {
        player_wake_service.start_new_day(player_entry.second, house_zone, bed_manager);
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

bool World::all_players_unconscious() const {
    const auto& all = players.all();
    return !all.empty() && std::all_of(all.begin(), all.end(), [](const auto& player_entry) {
        return player_entry.second.is_unconscious();
    });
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

void World::register_tool_handlers() {
    tool_handlers[ToolKind::TILL] = &World::till_tile;
    tool_handlers[ToolKind::WATER] = &World::water_tile;
    tool_handlers[ToolKind::PLANT] = &World::plant_seed;
    tool_handlers[ToolKind::PICKAXE] = &World::swing_pickaxe;
    tool_handlers[ToolKind::SWORD] = &World::swing_sword;
    tool_handlers[ToolKind::PLACE_CHEST] = &World::place_chest;
    tool_handlers[ToolKind::PLACE_DECORATION] = &World::place_decoration;

    pickaxe_handlers[ZoneType::DUNGEON] = &World::pickaxe_in_dungeon;
    pickaxe_handlers[ZoneType::HOUSE] = &World::pickaxe_decoration;
    pickaxe_handlers[ZoneType::FARM] = &World::pickaxe_decoration;
    pickaxe_handlers[ZoneType::BARN] = &World::pickaxe_decoration;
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

    const ItemType tool = player_ref.get_current_tool();
    const std::optional<ToolSpec> spec = tool_catalog.find(tool);
    if (!spec) {
        return;
    }

    // Arrancar la animación y agendar el efecto diferido a la mitad.
    player_ref.start_action(spec->action, TOOL_ACTION_DURATION_SECONDS);
    player_ref.schedule_tool_use(PendingToolUse{tool, tile, zone.id()},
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

    const std::optional<ToolSpec> spec = tool_catalog.find(use.tool);
    if (!spec) {
        return false;
    }

    const auto handler = tool_handlers.find(spec->kind);
    if (handler == tool_handlers.end()) {
        return false;
    }

    (this->*(handler->second))(player_ref, *zone, use.tile, use.tool);
    return spec->changes_inventory;
}

void World::till_tile(Player& player_ref, const Zone& zone, TilePos tile, ItemType) {
    farming_system.till(farm, player_ref, zone, tile, config.player.tool_energy_cost, event_log);
}

void World::water_tile(Player& player_ref, const Zone& zone, TilePos tile, ItemType) {
    farming_system.water(farm, player_ref, zone, tile, config.player.tool_energy_cost,
                         clock.elapsed(), event_log);
}

void World::plant_seed(Player& player_ref, const Zone& zone, TilePos tile, ItemType item) {
    farming_system.plant(farm, player_ref, zone, tile, crop_from_seed(item),
                         config.player.tool_energy_cost);
}

void World::swing_pickaxe(Player& player_ref, const Zone& zone, TilePos tile, ItemType) {
    const auto it = pickaxe_handlers.find(zone.type());
    if (it != pickaxe_handlers.end()) {
        (this->*(it->second))(player_ref, zone, tile);
    }
}

void World::pickaxe_in_dungeon(Player& player_ref, const Zone& zone, TilePos tile) {
    Zone* mutable_zone = world_map.find_zone(zone.id());
    if (mutable_zone != nullptr) {
        dungeon.handle_pickaxe(player_ref, *mutable_zone, tile, event_log,
                               config.player.tool_energy_cost);
    }
}

void World::pickaxe_decoration(Player& player_ref, const Zone& zone, TilePos tile) {
    decoration_system.pickup(farm, player_ref, zone, tile);
}

void World::place_chest(Player& player_ref, const Zone& zone, TilePos tile, ItemType) {
    chest_system.place(farm, player_ref, players, zone, tile, config.player.tool_energy_cost);
}

void World::place_decoration(Player& player_ref, const Zone& zone, TilePos tile, ItemType item) {
    decoration_system.place(farm, player_ref, players, zone, tile, item);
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

        if (result.hit_occurred) {
            const GameEventType event_type = result.death_event.has_value() ?
                                                     GameEventType::ENEMY_KILLED :
                                                     GameEventType::ENEMY_HIT;
            event_log.record(GameEvent{.type = event_type,
                                       .actor_id = player_ref.get_id(),
                                       .zone_id = zone.id(),
                                       .tile_x = tile.x,
                                       .tile_y = tile.y});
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

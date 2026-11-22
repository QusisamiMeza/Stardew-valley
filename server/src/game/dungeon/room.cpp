#include "room.h"

#include <algorithm>
#include <iostream>
#include <random>
#include <utility>

#include "enemy/orc.h"
#include "enemy/skeleton.h"
#include "enemy/skull.h"
#include "enemy/vampire.h"

namespace {
// La sala es la unica que decide que aparece, asi que el switch por tipo vive
// aca y no en el Enemy.
std::unique_ptr<Enemy> make_enemy(EnemyType type, uint32_t enemy_id, uint32_t group_id,
                                  uint16_t room_level, Position start, const EnemyConfig& stats) {
    switch (type) {
        case EnemyType::SKELETON:
            return std::make_unique<Skeleton>(enemy_id, group_id, room_level, start, stats);
        case EnemyType::ORC:
            return std::make_unique<Orc>(enemy_id, group_id, room_level, start, stats);
        case EnemyType::SKULL:
            return std::make_unique<Skull>(enemy_id, group_id, room_level, start, stats);
        case EnemyType::MALE_VAMPIRE:
            return std::make_unique<Vampire>(enemy_id, group_id, room_level, VampireGender::MALE,
                                             start, stats);
        case EnemyType::FEMALE_VAMPIRE:
            return std::make_unique<Vampire>(enemy_id, group_id, room_level, VampireGender::FEMALE,
                                             start, stats);
    }
    return nullptr;
}

bool is_vampire(EnemyType type) {
    return type == EnemyType::MALE_VAMPIRE || type == EnemyType::FEMALE_VAMPIRE;
}

// El enemigo se para en el centro de la celda, no en su esquina.
Position tile_center(TilePos tile) {
    return Position(static_cast<float>(tile.x) + 0.5f, static_cast<float>(tile.y) + 0.5f);
}

TilePos tile_of(const Enemy& enemy) {
    const Position pos = enemy.position();
    return TilePos{tile_coord(pos.x), tile_coord(pos.y)};
}
}  // namespace

Room::Room(uint16_t zone_id, uint8_t room_level, const CombatConfig& config):
        zone_id(zone_id),
        room_level(room_level),
        gen(std::random_device{}()),
        next_rock_id(1),
        rocks(),
        enemy_spawn_hints(),
        chests(),
        config(config) {}

uint16_t Room::get_zone_id() const { return zone_id; }

uint8_t Room::get_level() const { return room_level; }

uint32_t Room::take_enemy_id() { return next_enemy_id++; }

uint32_t Room::take_group_id() { return next_spawn_group_id++; }
void Room::load_editor_hints(const Zone& zone) {
    // TODO: integrar con trap hints
    enemy_spawn_hints.clear();
    chests.clear();
    for (const auto& entity: zone.entities()) {
        const TilePos pos{static_cast<uint16_t>(entity.x), static_cast<uint16_t>(entity.y)};
        if (entity.label == "enemy_spawn" || entity.kind == EntityKind::SPAWN_POINT) {
            enemy_spawn_hints.push_back(pos);
        } else if (entity.label == "chest") {
            chests.push_back(DungeonChest{pos, 100, false});
        }
    }
}

bool Room::is_tile_occupied(const Zone& zone, TilePos tile) const {
    for (const auto& rock: rocks) {
        if (!rock.is_destroyed() && rock.get_position() == tile) {
            return true;
        }
    }

    if (zone.is_occupied_at(tile.x, tile.y) ||
        zone.find_entity_at(EntityKind::PORTAL, tile.x, tile.y) != nullptr) {
        return true;
    }

    if (has_enemy_at(tile) || has_trap_at(tile)) {
        return true;
    }

    return false;
}

std::vector<TilePos> Room::collect_walkable_tiles(const Zone& zone,
                                                  const std::set<TilePos>& reserved) const {
    std::vector<TilePos> candidates;

    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            const TilePos pos{x, y};
            if (reserved.contains(pos)) {
                continue;
            }
            if (!zone.is_solid_at(x, y) && !is_tile_occupied(zone, pos)) {
                candidates.push_back(pos);
            }
        }
    }

    return candidates;
}

std::vector<TilePos> Room::collect_spawnable_tiles(const Zone& zone) const {
    if (!enemy_spawn_hints.empty()) {
        std::vector<TilePos> valid_hints;
        for (const TilePos& pos: enemy_spawn_hints) {
            if (!zone.is_solid_at(pos.x, pos.y) && !is_tile_occupied(zone, pos)) {
                valid_hints.push_back(pos);
            }
        }
        if (!valid_hints.empty()) {
            return valid_hints;
        }
    }
    return collect_walkable_tiles(zone, {});
}

void Room::spawn_minerals(Zone& zone, const MineralCatalog& catalog, uint8_t count,
                          const std::set<TilePos>& reserved) {
    if (room_level == DUNGEON_ENTRANCE_LEVEL) {
        return;
    }

    clear_minerals(zone);

    const std::vector<ItemType> available = catalog.available_types_for_room(room_level);
    if (available.empty()) {
        return;
    }

    std::vector<TilePos> candidates = collect_walkable_tiles(zone, reserved);
    if (candidates.empty()) {
        return;
    }

    std::shuffle(candidates.begin(), candidates.end(), gen);

    const std::size_t spawn_total = std::min(static_cast<std::size_t>(count), candidates.size());
    int rock_tile_idx = zone.tile_index_of_asset_path("farm/objects/rock.png");
    if (rock_tile_idx == -1) {
        rock_tile_idx = zone.tile_index_of("rock");
    }

    std::uniform_int_distribution<std::size_t> type_dist(0, available.size() - 1);

    for (std::size_t i = 0; i < spawn_total; ++i) {
        const TilePos pos = candidates[i];
        const ItemType chosen_type = available[type_dist(gen)];

        rocks.emplace_back(next_rock_id++, chosen_type, pos, catalog);

        if (rock_tile_idx != -1) {
            zone.set_tile(pos.x, pos.y, TileLayer::FOREGROUND,
                          static_cast<uint16_t>(rock_tile_idx));
        }
    }
}

MineralRock* Room::find_rock_at(TilePos tile) {
    for (auto& rock: rocks) {
        if (!rock.is_destroyed() && rock.get_position() == tile) {
            return &rock;
        }
    }
    return nullptr;
}

DungeonChest* Room::find_chest_at(TilePos tile) {
    for (auto& chest: chests) {
        if (chest.position == tile) {
            return &chest;
        }
    }
    return nullptr;
}

bool Room::hit_rock(Player& player, Zone& zone, TilePos tile, const MineralCatalog& catalog,
                    GameEventLog& events, uint16_t energy_cost) {
    MineralRock* rock = find_rock_at(tile);
    if (rock == nullptr) {
        return false;
    }

    player.spend_energy(energy_cost);

    const MineResult result = rock->hit(1, catalog, gen);
    if (result.rock_destroyed) {
        zone.clear_tile(tile.x, tile.y, TileLayer::FOREGROUND);

        if (result.dropped_item != ItemType::NONE && result.quantity > 0) {
            player.add_item(result.dropped_item, result.quantity);
        }

        if (result.triggered_orc_ambush) {
            spawn_group(zone, EnemyType::ORC, tile, take_group_id());
        }
    }

    const GameEventType event_type = result.rock_destroyed ? GameEventType::ROCK_BROKEN
                                                           : GameEventType::ROCK_HIT;
    events.record(GameEvent{.type = event_type,
                            .actor_id = player.get_id(),
                            .zone_id = zone.id(),
                            .tile_x = tile.x,
                            .tile_y = tile.y});

    return true;
}

Enemy* Room::find_alive_enemy_at(TilePos tile) {
    for (auto& enemy: enemies) {
        if (enemy != nullptr && enemy->is_alive() && tile_of(*enemy) == tile) {
            return enemy.get();
        }
    }
    return nullptr;
}

bool Room::has_enemy_at(TilePos tile) const {
    for (const auto& enemy: enemies) {
        if (enemy != nullptr && tile_of(*enemy) == tile) {
            return true;
        }
    }
    return false;
}

HitEnemyResult Room::hit_enemy(Player& player, TilePos tile, uint16_t energy_cost) {
    Enemy* hit_target = find_alive_enemy_at(tile);

    if (hit_target == nullptr) {
        return HitEnemyResult{false, std::nullopt};
    }

    uint16_t damage = player.get_damage();
    hit_target->take_damage(damage, player.get_id(), gen);
    player.spend_energy(energy_cost);

    std::optional<DeathEvent> death_event = hit_target->pop_death_event();
    if (death_event.has_value()) {
        for (std::size_t index = 0; index < death_event->drops.size(); ++index) {
            const ItemDropped& drop = death_event->drops[index];
            if (drop.item == ItemType::GOLD) {
                player.add_gold(drop.quantity);
            } else if (drop.item != ItemType::NONE && drop.quantity > 0) {
                player.add_item(drop.item, drop.quantity);
            }
        }
    }

    return HitEnemyResult{true, death_event};
}

bool Room::open_chest(Player& player, TilePos tile) {
    DungeonChest* chest = find_chest_at(tile);
    if (chest == nullptr || chest->opened) {
        return false;
    }

    chest->opened = true;
    player.add_gold(chest->gold_reward);
    return true;
}

void Room::clear_minerals(Zone& zone) {
    for (const auto& rock: rocks) {
        if (!rock.is_destroyed()) {
            zone.clear_tile(rock.get_position().x, rock.get_position().y, TileLayer::FOREGROUND);
        }
    }
    rocks.clear();
}

std::vector<TilePos> Room::find_free_cluster(const Zone& zone, TilePos center,
                                             std::size_t needed) const {
    std::vector<TilePos> spots;

    // Recorre desde el centro (r = 0) hacia afuera (r = 2) para no sesgar a (-2, -2)
    for (int r = 0; r <= 2; ++r) {
        for (int dy = -r; dy <= r; ++dy) {
            for (int dx = -r; dx <= r; ++dx) {
                if (std::abs(dx) != r && std::abs(dy) != r) {
                    continue;
                }

                const int nx = static_cast<int>(center.x) + dx;
                const int ny = static_cast<int>(center.y) + dy;
                if (nx < 0 || ny < 0) {
                    continue;
                }

                const TilePos pos{static_cast<uint16_t>(nx), static_cast<uint16_t>(ny)};
                if (zone.is_solid_at(pos.x, pos.y) || is_tile_occupied(zone, pos)) {
                    continue;
                }

                spots.push_back(pos);
                if (spots.size() == needed) {
                    return spots;
                }
            }
        }
    }
    return spots;
}


void Room::add_enemy(const Zone& zone, std::unique_ptr<Enemy> enemy) {
    if (enemy == nullptr) {
        return;
    }

    enemy->set_zone_id(zone.id());
    enemies.push_back(std::move(enemy));
}


void Room::spawn_vampire_pair(const Zone& zone, TilePos center, uint32_t group_id) {
    const std::vector<TilePos> spots = find_free_cluster(zone, center, 2);
    if (spots.size() < 2) {
        return;
    }

    auto male = std::make_unique<Vampire>(take_enemy_id(), group_id, room_level,
                                          VampireGender::MALE, tile_center(spots[0]),
                                          config.for_type(EnemyType::MALE_VAMPIRE));
    auto female = std::make_unique<Vampire>(take_enemy_id(), group_id, room_level,
                                            VampireGender::FEMALE, tile_center(spots[1]),
                                            config.for_type(EnemyType::FEMALE_VAMPIRE));

    male->bind_partner(female.get());
    female->bind_partner(male.get());

    add_enemy(zone, std::move(male));
    add_enemy(zone, std::move(female));
}


void Room::spawn_group(const Zone& zone, EnemyType type, TilePos center, uint32_t group_id) {
    if (is_vampire(type)) {
        spawn_vampire_pair(zone, center, group_id);
        return;
    }

    const EnemyConfig stats = config.for_type(type);
    std::uniform_int_distribution<std::size_t> size_dist(stats.group_min, stats.group_max);
    const std::size_t wanted = size_dist(gen);

    const std::vector<TilePos> spots = find_free_cluster(zone, center, wanted);
    if (spots.size() < stats.group_min) {
        return;
    }

    for (const TilePos& pos: spots) {
        add_enemy(zone,
                  make_enemy(type, take_enemy_id(), group_id, room_level, tile_center(pos), stats));
    }
}

void Room::spawn_enemies(const Zone& zone) {
    enemies.clear();
    projectiles.clear();
    next_enemy_id = 1;
    next_projectile_id = 1;
    next_spawn_group_id = 1;

    if (room_level == DUNGEON_ENTRANCE_LEVEL) {
        return;
    }

    std::vector<EnemyType> available = config.for_level(room_level);
    // Evita doble probabilidad de pareja de vampiros (MALE_VAMPIRE ya spawnea a ambos)
    std::erase(available, EnemyType::FEMALE_VAMPIRE);

    std::vector<TilePos> candidates = collect_spawnable_tiles(zone);
    if (available.empty() || candidates.empty()) {
        return;
    }

    std::shuffle(candidates.begin(), candidates.end(), gen);

    std::uniform_int_distribution<std::size_t> groups_dist(min_groups_per_level,
                                                           max_groups_per_level);
    const std::size_t groups = std::min(groups_dist(gen), candidates.size());

    for (std::size_t i = 0; i < groups && !available.empty(); ++i) {
        std::uniform_int_distribution<std::size_t> type_dist(0, available.size() - 1);
        const EnemyType chosen_type = available[type_dist(gen)];

        spawn_group(zone, chosen_type, candidates[i], take_group_id());

        if (chosen_type == EnemyType::SKULL) {
            std::erase(available, EnemyType::SKULL);
        }
    }
}

Enemy* Room::place_enemy(const Zone& zone, EnemyType type, TilePos tile) {
    auto enemy = make_enemy(type, take_enemy_id(), take_group_id(), room_level, tile_center(tile),
                            config.for_type(type));
    Enemy* placed = enemy.get();
    add_enemy(zone, std::move(enemy));
    return placed;
}

// No discrimina vivos o muertos para que los muertos queden como obstaculos
void Room::collect_bodies(std::vector<const Body*>& out) const {
    for (const auto& enemy: enemies) {
        if (enemy != nullptr) {
            out.push_back(&enemy->get_body());
        }
    }
}

Player* Room::find_closest_prey(Position from, PlayerRegistry& players) const {
    Player* closest = nullptr;
    float best_dist_sq = 0.0f;

    for (auto& [id, player]: players.all()) {
        if (player.get_body().player_zone_id != zone_id || player.is_unconscious()) {
            continue;
        }

        const Position p = player.position();
        const float dist_sq = distance_sq(from, p);

        if (closest == nullptr || dist_sq < best_dist_sq) {
            closest = &player;
            best_dist_sq = dist_sq;
        }
    }

    return closest;
}


void Room::damage_player(Player& victim, uint16_t damage) {
    victim.take_damage(damage);
    damaged_players.insert(victim.get_id());

    // Solo cae sangre en el instante en que un golpe deja al jugador <= 20% (o muerto)
    // Si el jugador ya tenia menos de 20 antes de ser atacado,el golpe tambien lo hace sangrar.
    check_blood_spilled(victim);
}

void Room::update(float delta_time, const Zone& zone, PlayerRegistry& players,
                  const std::vector<const Body*>& obstacles, const MovementSystem& movement) {
    for (auto& enemy: enemies) {
        if (enemy == nullptr) {
            continue;
        }

        Player* prey = enemy->is_alive() ? find_closest_prey(enemy->position(), players) : nullptr;

        if (prey != nullptr) {
            enemy->chase(prey->get_body());
        } else {
            enemy->forget_prey();
        }

        enemy->update(delta_time, gen);

        if (enemy->is_alive() && enemy->is_moving()) {
            movement.move(zone, enemy->get_body(), enemy->next_position(delta_time), obstacles);
        }

        if (auto proj = enemy->pop_projectile(); proj.has_value()) {
            proj->id = next_projectile_id++;
            projectiles.push_back(*proj);
        }

        const auto dmg = enemy->pop_melee_hit();
        if (dmg.has_value() && prey != nullptr) {
            damage_player(*prey, *dmg);
        }
    }

    update_projectiles(delta_time, zone, players, movement);
    update_traps(delta_time, players);
}

void Room::check_blood_spilled(const Player& victim) {
    // Gravemente herido (<= 20% de vida) o muerto/inconsciente
    if (victim.get_health_percent() > 20) {
        return;
    }

    for (auto& enemy: enemies) {
        // notify_blood_nearby despierta a los cadaveres de vampiro de la sala
        if (enemy != nullptr && !enemy->is_alive()) {
            enemy->notify_blood_nearby();
        }
    }
}

void Room::update_projectiles(float delta_time, const Zone& zone, PlayerRegistry& players,
                              const MovementSystem& movement) {
    auto it = projectiles.begin();
    while (it != projectiles.end()) {
        it->update(delta_time);

        if (!zone.contains(it->body.pos.x, it->body.pos.y) ||
            movement.overlaps_blocked_tile(zone, it->body)) {
            it = projectiles.erase(it);
            continue;
        }

        bool hit_player = false;
        for (auto& [id, player]: players.all()) {
            if (player.is_unconscious()) {
                continue;
            }
            if (it->body.collides_with(player.get_body())) {
                damage_player(player, it->damage);
                hit_player = true;
                break;
            }
        }

        if (hit_player) {
            it = projectiles.erase(it);
        } else {
            ++it;
        }
    }
}

bool Room::is_near_portal(const Zone& zone, TilePos tile) const {
    for (const auto& entity: zone.entities()) {
        if (entity.kind == EntityKind::PORTAL) {
            const int dx = std::abs(static_cast<int>(tile.x) - static_cast<int>(entity.x));
            const int dy = std::abs(static_cast<int>(tile.y) - static_cast<int>(entity.y));
            if (dx + dy <= 1) {
                return true;
            }
        }
    }
    return false;
}

bool Room::has_trap_at(TilePos tile) const {
    for (const auto& trap: traps) {
        if (trap.tile == tile) {
            return true;
        }
    }
    return false;
}

float Room::random_initial_delay() {
    std::uniform_real_distribution<float> dist(0.0f, config.trap_inactive_duration);
    return dist(gen);
}

std::vector<FlameSetup> Room::collect_flamethrower_walls(const Zone& zone,
                                                         const std::set<TilePos>& reserved) const {
    std::vector<FlameSetup> candidates;

    // Recorremos paredes (sólidas) para soportar las 4 direcciones
    for (uint16_t y = 0; y < zone.height(); ++y) {
        for (uint16_t x = 0; x < zone.width(); ++x) {
            if (!zone.is_solid_at(x, y)) {
                continue;
            }

            if (y + 1 < zone.height() && !zone.is_solid_at(x, y + 1)) {
                candidates.push_back({TilePos{x, static_cast<uint16_t>(y + 1)}, Direction::DOWN});
            }

            if (y > 0 && !zone.is_solid_at(x, y - 1)) {
                candidates.push_back({TilePos{x, static_cast<uint16_t>(y - 1)}, Direction::UP});
            }

            if (x + 1 < zone.width() && !zone.is_solid_at(x + 1, y)) {
                candidates.push_back({TilePos{static_cast<uint16_t>(x + 1), y}, Direction::RIGHT});
            }

            if (x > 0 && !zone.is_solid_at(x - 1, y)) {
                candidates.push_back({TilePos{static_cast<uint16_t>(x - 1), y}, Direction::LEFT});
            }
        }
    }

    std::erase_if(candidates, [&](const FlameSetup& setup) {
        return reserved.contains(setup.damage_tile) || is_near_portal(zone, setup.damage_tile) ||
               has_trap_at(setup.damage_tile);
    });

    return candidates;
}

void Room::spawn_spikes(const Zone& zone, const std::set<TilePos>& reserved) {
    // TODO integrar con hints
    std::vector<TilePos> candidates = collect_walkable_tiles(zone, reserved);
    std::erase_if(candidates, [&](TilePos pos) { return is_near_portal(zone, pos); });
    std::shuffle(candidates.begin(), candidates.end(), gen);

    std::uniform_int_distribution<std::size_t> count_dist(config.min_spikes_per_room,
                                                          config.max_spikes_per_room);
    const std::size_t count = std::min(count_dist(gen), candidates.size());

    for (std::size_t i = 0; i < count; ++i) {
        Trap trap(next_trap_id++, TrapType::SPIKES, candidates[i], Direction::NONE);
        trap.time_left = random_initial_delay();
        traps.push_back(trap);
        std::cout << "Nivel " << static_cast<int>(room_level) << ": pinches en la celda ("
                  << candidates[i].x << ", " << candidates[i].y << ")\n";
    }
}

void Room::spawn_flamethrowers(const Zone& zone, const std::set<TilePos>& reserved) {
    // TODO: integrar con hints
    std::vector<FlameSetup> candidates = collect_flamethrower_walls(zone, reserved);

    std::shuffle(candidates.begin(), candidates.end(), gen);
    std::uniform_int_distribution<std::size_t> count_dist(config.min_flamethrowers_per_room,
                                                          config.max_flamethrowers_per_room);
    const std::size_t count = count_dist(gen);

    std::size_t placed = 0;
    for (std::size_t i = 0; i < candidates.size() && placed < count; ++i) {
        if (has_trap_at(candidates[i].damage_tile)) {
            continue;
        }
        ++placed;
        Trap trap(next_trap_id++, TrapType::FLAMETHROWER, candidates[i].damage_tile,
                  candidates[i].facing);
        trap.time_left = random_initial_delay();
        traps.push_back(trap);
        std::cout << "Nivel " << static_cast<int>(room_level)
                  << ": lanzallamas que pega en la celda (" << candidates[i].damage_tile.x << ", "
                  << candidates[i].damage_tile.y << ")\n";
    }
}

void Room::spawn_traps(const Zone& zone, const std::set<TilePos>& reserved) {
    traps.clear();
    next_trap_id = 1;

    if (room_level == DUNGEON_ENTRANCE_LEVEL) {
        return;
    }

    spawn_spikes(zone, reserved);
    spawn_flamethrowers(zone, reserved);
}

void Room::update_traps(float delta_time, PlayerRegistry& players) {
    for (auto& trap: traps) {
        trap.time_left -= delta_time;

        if (trap.time_left <= 0.0f) {
            trap.active = !trap.active;
            trap.time_left +=
                    trap.active ? config.trap_active_duration : config.trap_inactive_duration;
            if (!trap.active) {
                trap.player_cooldowns.clear();
            }
        }

        if (!trap.active) {
            continue;
        }

        for (auto it = trap.player_cooldowns.begin(); it != trap.player_cooldowns.end();) {
            it->second -= delta_time;
            if (it->second <= 0.0f) {
                it = trap.player_cooldowns.erase(it);
            } else {
                ++it;
            }
        }

        for (auto& [player_id, player]: players.all()) {
            if (player.zone_id() != zone_id || player.is_unconscious()) {
                continue;
            }
            if (!interaction::touches_tile(player.get_body(), trap.tile)) {
                continue;
            }
            if (!trap.player_cooldowns.contains(player_id)) {
                damage_player(player, config.trap_damage);
                trap.player_cooldowns[player_id] = config.trap_damage_interval;
            }
        }
    }
}

void Room::reset(Zone& zone, const MineralCatalog& catalog, uint8_t mineral_count,
                 const std::set<TilePos>& reserved) {
    // TODO: ver si es necesario que respawneen minerales tambien
    enemies.clear();
    damaged_players.clear();
    clear_minerals(zone);
    spawn_traps(zone, reserved);
    spawn_minerals(zone, catalog, mineral_count, reserved);
    spawn_enemies(zone);
}


void Room::fill_snapshot(WorldSnapshot& out) const {
    for (std::size_t index = 0; index < enemies.size(); ++index) {
        const auto& enemy = enemies[index];
        if (enemy != nullptr) {
            out.enemies.push_back(enemy->to_snapshot());
        }
    }

    for (std::size_t index = 0; index < projectiles.size(); ++index) {
        out.projectiles.push_back(projectiles[index].to_snapshot());
    }

    for (std::size_t index = 0; index < rocks.size(); ++index) {
        const MineralRock& rock = rocks[index];
        if (!rock.is_destroyed()) {
            out.minerals.push_back(rock.to_snapshot(zone_id));
        }
    }
}

bool Room::has_skull() const {
    for (std::size_t index = 0; index < enemies.size(); ++index) {
        const auto& enemy = enemies[index];
        if (enemy != nullptr && enemy->get_type() == EnemyType::SKULL) {
            return true;
        }
    }
    return false;
}

bool Room::player_took_damage(uint32_t player_id) const {
    return damaged_players.contains(player_id);
}

void Room::clear_player_damage_status(uint32_t player_id) { damaged_players.erase(player_id); }

const std::vector<MineralRock>& Room::get_rocks() const { return rocks; }

const std::vector<std::unique_ptr<Enemy>>& Room::get_enemies() const { return enemies; }

const std::vector<TilePos>& Room::get_enemy_spawn_hints() const { return enemy_spawn_hints; }

const std::vector<DungeonChest>& Room::get_chests() const { return chests; }

const std::vector<Projectile>& Room::get_projectiles() const { return projectiles; }

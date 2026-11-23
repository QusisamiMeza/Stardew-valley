#include "save_serializer.h"

#include <algorithm>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

namespace {

uint8_t parse_uint8(int64_t val, uint8_t default_val = 0) {
    if (val < 0 || val > 255) {
        return default_val;
    }
    return static_cast<uint8_t>(val);
}

uint16_t parse_uint16(int64_t val, uint16_t default_val = 0) {
    if (val < 0 || val > 65535) {
        return default_val;
    }
    return static_cast<uint16_t>(val);
}

uint32_t parse_uint32(int64_t val, uint32_t default_val = 0) {
    if (val < 0 || static_cast<uint64_t>(val) > 4294967295ULL) {
        return default_val;
    }
    return static_cast<uint32_t>(val);
}

uint32_t parse_gold(int64_t val) {
    if (val < 0) {
        return 0;
    }
    if (val > static_cast<int64_t>(UINT32_MAX)) {
        return UINT32_MAX;
    }
    return static_cast<uint32_t>(val);
}

Direction parse_direction(int64_t val) {
    switch (val) {
        case static_cast<int64_t>(Direction::UP):
            return Direction::UP;
        case static_cast<int64_t>(Direction::DOWN):
            return Direction::DOWN;
        case static_cast<int64_t>(Direction::LEFT):
            return Direction::LEFT;
        case static_cast<int64_t>(Direction::RIGHT):
            return Direction::RIGHT;
        case static_cast<int64_t>(Direction::NONE):
            return Direction::NONE;
        default:
            return Direction::DOWN;
    }
}

CropType parse_crop_type(int64_t val) {
    switch (val) {
        case static_cast<int64_t>(CropType::NONE):
            return CropType::NONE;
        case static_cast<int64_t>(CropType::STRAWBERRY):
            return CropType::STRAWBERRY;
        case static_cast<int64_t>(CropType::GREEN_ONION):
            return CropType::GREEN_ONION;
        case static_cast<int64_t>(CropType::POTATO):
            return CropType::POTATO;
        case static_cast<int64_t>(CropType::PUMPKIN):
            return CropType::PUMPKIN;
        default:
            return CropType::NONE;
    }
}

AnimalType parse_animal_type(int64_t val) {
    switch (val) {
        case static_cast<int64_t>(AnimalType::COW):
            return AnimalType::COW;
        case static_cast<int64_t>(AnimalType::HEN):
            return AnimalType::HEN;
        default:
            return AnimalType::NONE;
    }
}

ItemType parse_item_type(int64_t val) {
    // Los ItemType son contiguos: write_slots guarda el valor numerico y aca
    // hay que aceptar todos (semillas, productos y muebles incluidos), no solo
    // los que existian cuando se escribio este parser.
    if (val < static_cast<int64_t>(ItemType::NONE) || val > static_cast<int64_t>(ItemType::LAST)) {
        return ItemType::NONE;
    }
    return static_cast<ItemType>(val);
}

// Los slots de un inventario o un cofre, en el mismo formato para los dos.
toml::array write_slots(const std::vector<InventorySlot>& slots) {
    toml::array arr;
    for (const auto& slot: slots) {
        toml::table s_tbl;
        s_tbl.insert_or_assign("type", static_cast<int64_t>(slot.type));
        s_tbl.insert_or_assign("quantity", static_cast<int64_t>(slot.quantity));
        s_tbl.insert_or_assign("quality", static_cast<int64_t>(slot.quality));
        arr.push_back(std::move(s_tbl));
    }
    return arr;
}

// Un slot sin cantidad o de tipo desconocido vuelve vacio.
std::vector<InventorySlot> parse_slots(const toml::array& arr) {
    std::vector<InventorySlot> slots;
    for (const auto& node: arr) {
        const auto* s_tbl = node.as_table();
        if (!s_tbl)
            continue;
        InventorySlot slot;
        slot.type = parse_item_type((*s_tbl)["type"].value_or<int64_t>(0));
        slot.quantity = parse_uint8((*s_tbl)["quantity"].value_or<int64_t>(0));
        slot.quality = parse_uint8((*s_tbl)["quality"].value_or<int64_t>(0));
        if (slot.quantity == 0 || slot.type == ItemType::NONE) {
            slot.type = ItemType::NONE;
            slot.quantity = 0;
            slot.quality = 0;
        }
        slots.push_back(slot);
    }
    return slots;
}

}  // namespace

std::string SaveSerializer::serialize(const GameSave& save) const {
    toml::table tbl;
    tbl.insert_or_assign("version", static_cast<int64_t>(save.version));
    tbl.insert_or_assign("game_name", save.game_name);
    tbl.insert_or_assign("invite_code", save.invite_code);
    tbl.insert_or_assign("map_id", save.map_id);
    tbl.insert_or_assign("owner_username", save.owner_username);
    tbl.insert_or_assign("owner_name", save.owner_name);
    tbl.insert_or_assign("multiplayer", save.multiplayer);

    toml::table owner_app;
    owner_app.insert_or_assign("hat", save.owner_appearance.hat);
    owner_app.insert_or_assign("hair", save.owner_appearance.hair);
    owner_app.insert_or_assign("shirt", save.owner_appearance.shirt);
    owner_app.insert_or_assign("pants", save.owner_appearance.pants);
    tbl.insert_or_assign("owner_appearance", std::move(owner_app));

    toml::array players_arr;
    for (const auto& player: save.players) {
        toml::table p_tbl;
        p_tbl.insert_or_assign("username", player.username);
        p_tbl.insert_or_assign("name", player.name);
        p_tbl.insert_or_assign("pos_x", static_cast<double>(player.pos_x));
        p_tbl.insert_or_assign("pos_y", static_cast<double>(player.pos_y));
        p_tbl.insert_or_assign("zone_id", static_cast<int64_t>(player.zone_id));
        p_tbl.insert_or_assign("facing", static_cast<int64_t>(player.facing));
        p_tbl.insert_or_assign("health_current", static_cast<int64_t>(player.health_current));
        p_tbl.insert_or_assign("health_max", static_cast<int64_t>(player.health_max));
        p_tbl.insert_or_assign("energy_current", static_cast<int64_t>(player.energy_current));
        p_tbl.insert_or_assign("energy_max", static_cast<int64_t>(player.energy_max));
        p_tbl.insert_or_assign("gold", static_cast<int64_t>(player.gold));
        p_tbl.insert_or_assign("equipped_slot", static_cast<int64_t>(player.equipped_slot));
        if (player.bed_slot.has_value()) {
            p_tbl.insert_or_assign("bed_slot", static_cast<int64_t>(*player.bed_slot));
        } else {
            p_tbl.insert_or_assign("bed_slot", static_cast<int64_t>(-1));
        }

        toml::table app;
        app.insert_or_assign("hat", player.appearance.hat);
        app.insert_or_assign("hair", player.appearance.hair);
        app.insert_or_assign("shirt", player.appearance.shirt);
        app.insert_or_assign("pants", player.appearance.pants);
        p_tbl.insert_or_assign("appearance", std::move(app));

        p_tbl.insert_or_assign("inventory", write_slots(player.inventory));

        players_arr.push_back(std::move(p_tbl));
    }
    tbl.insert_or_assign("players", std::move(players_arr));

    toml::array farm_arr;
    for (const auto& tile: save.farm_tiles) {
        toml::table f_tbl;
        f_tbl.insert_or_assign("tile_x", static_cast<int64_t>(tile.tile_x));
        f_tbl.insert_or_assign("tile_y", static_cast<int64_t>(tile.tile_y));
        f_tbl.insert_or_assign("waterings_today", static_cast<int64_t>(tile.waterings_today));
        f_tbl.insert_or_assign("crop", static_cast<int64_t>(tile.crop));
        f_tbl.insert_or_assign("days_growing", static_cast<int64_t>(tile.days_growing));
        f_tbl.insert_or_assign("late_waterings", static_cast<int64_t>(tile.late_waterings));
        f_tbl.insert_or_assign("days_ready", static_cast<int64_t>(tile.days_ready));
        farm_arr.push_back(std::move(f_tbl));
    }
    tbl.insert_or_assign("farm_tiles", std::move(farm_arr));

    toml::array animals_arr;
    for (const auto& animal: save.animals) {
        toml::table a_tbl;
        a_tbl.insert_or_assign("type", static_cast<int64_t>(animal.type));
        a_tbl.insert_or_assign("days_since_product",
                               static_cast<int64_t>(animal.days_since_product));
        a_tbl.insert_or_assign("pos_x", static_cast<double>(animal.pos_x));
        a_tbl.insert_or_assign("pos_y", static_cast<double>(animal.pos_y));
        a_tbl.insert_or_assign("zone_id", static_cast<int64_t>(animal.zone_id));
        animals_arr.push_back(std::move(a_tbl));
    }
    tbl.insert_or_assign("animals", std::move(animals_arr));

    toml::array chests_arr;
    for (const auto& chest: save.chests) {
        toml::table c_tbl;
        c_tbl.insert_or_assign("zone_id", static_cast<int64_t>(chest.zone_id));
        c_tbl.insert_or_assign("tile_x", static_cast<int64_t>(chest.tile_x));
        c_tbl.insert_or_assign("tile_y", static_cast<int64_t>(chest.tile_y));
        c_tbl.insert_or_assign("object_id", static_cast<int64_t>(chest.object_id));
        c_tbl.insert_or_assign("slots", write_slots(chest.slots));
        chests_arr.push_back(std::move(c_tbl));
    }
    tbl.insert_or_assign("chests", std::move(chests_arr));

    toml::array furniture_arr;
    for (const auto& piece: save.furniture) {
        toml::table f_tbl;
        f_tbl.insert_or_assign("zone_id", static_cast<int64_t>(piece.zone_id));
        f_tbl.insert_or_assign("tile_x", static_cast<int64_t>(piece.tile_x));
        f_tbl.insert_or_assign("tile_y", static_cast<int64_t>(piece.tile_y));
        f_tbl.insert_or_assign("object_id", static_cast<int64_t>(piece.object_id));
        f_tbl.insert_or_assign("type", static_cast<int64_t>(piece.type));
        furniture_arr.push_back(std::move(f_tbl));
    }
    tbl.insert_or_assign("furniture", std::move(furniture_arr));

    std::ostringstream ss;
    ss << tbl;
    return ss.str();
}

GameSave SaveSerializer::deserialize(const std::string& toml_content) const {
    toml::table tbl = toml::parse(toml_content);

    int64_t version = tbl["version"].value_or<int64_t>(0);
    if (version != 1) {
        throw std::runtime_error("SaveSerializer: version de save incompatible o desconocida");
    }

    GameSave save;
    save.version = static_cast<uint32_t>(version);
    save.game_name = tbl["game_name"].value_or("");
    save.invite_code = tbl["invite_code"].value_or("");
    save.map_id = tbl["map_id"].value_or("");
    save.owner_username = tbl["owner_username"].value_or("");
    save.owner_name = tbl["owner_name"].value_or("");
    save.multiplayer = tbl["multiplayer"].value_or(false);

    if (const auto* owner_app = tbl["owner_appearance"].as_table()) {
        save.owner_appearance.hat = parse_uint8((*owner_app)["hat"].value_or<int64_t>(0));
        save.owner_appearance.hair = parse_uint8((*owner_app)["hair"].value_or<int64_t>(0));
        save.owner_appearance.shirt = parse_uint8((*owner_app)["shirt"].value_or<int64_t>(0));
        save.owner_appearance.pants = parse_uint8((*owner_app)["pants"].value_or<int64_t>(0));
    }

    if (const auto* players_arr = tbl["players"].as_array()) {
        for (const auto& node: *players_arr) {
            const auto* p_tbl = node.as_table();
            if (!p_tbl)
                continue;
            PlayerSave p;
            p.username = (*p_tbl)["username"].value_or("");
            p.name = (*p_tbl)["name"].value_or("");
            p.pos_x = static_cast<float>((*p_tbl)["pos_x"].value_or<double>(0.0));
            p.pos_y = static_cast<float>((*p_tbl)["pos_y"].value_or<double>(0.0));
            p.zone_id = parse_uint16((*p_tbl)["zone_id"].value_or<int64_t>(0));
            p.facing = parse_direction((*p_tbl)["facing"].value_or<int64_t>(0));
            p.health_max = std::max<uint16_t>(
                    1, parse_uint16((*p_tbl)["health_max"].value_or<int64_t>(100), 100));
            p.health_current = std::min(
                    p.health_max,
                    parse_uint16((*p_tbl)["health_current"].value_or<int64_t>(p.health_max),
                                 p.health_max));
            p.energy_max = std::max<uint16_t>(
                    1, parse_uint16((*p_tbl)["energy_max"].value_or<int64_t>(100), 100));
            p.energy_current = std::min(
                    p.energy_max,
                    parse_uint16((*p_tbl)["energy_current"].value_or<int64_t>(p.energy_max),
                                 p.energy_max));
            p.gold = parse_gold((*p_tbl)["gold"].value_or<int64_t>(0));
            p.equipped_slot = parse_uint8((*p_tbl)["equipped_slot"].value_or<int64_t>(0));
            const int64_t raw_bed_slot = (*p_tbl)["bed_slot"].value_or<int64_t>(-1);
            if (raw_bed_slot >= 0) {
                p.bed_slot = static_cast<uint16_t>(raw_bed_slot);
            } else {
                p.bed_slot = std::nullopt;
            }

            if (const auto* app = (*p_tbl)["appearance"].as_table()) {
                p.appearance.hat = parse_uint8((*app)["hat"].value_or<int64_t>(0));
                p.appearance.hair = parse_uint8((*app)["hair"].value_or<int64_t>(0));
                p.appearance.shirt = parse_uint8((*app)["shirt"].value_or<int64_t>(0));
                p.appearance.pants = parse_uint8((*app)["pants"].value_or<int64_t>(0));
            }

            if (const auto* inv_arr = (*p_tbl)["inventory"].as_array()) {
                p.inventory = parse_slots(*inv_arr);
            }
            save.players.push_back(std::move(p));
        }
    }

    if (const auto* farm_arr = tbl["farm_tiles"].as_array()) {
        for (const auto& node: *farm_arr) {
            const auto* f_tbl = node.as_table();
            if (!f_tbl)
                continue;
            FarmTileSave tile;
            tile.tile_x = parse_uint16((*f_tbl)["tile_x"].value_or<int64_t>(0));
            tile.tile_y = parse_uint16((*f_tbl)["tile_y"].value_or<int64_t>(0));
            tile.waterings_today = parse_uint8((*f_tbl)["waterings_today"].value_or<int64_t>(0));
            tile.crop = parse_crop_type((*f_tbl)["crop"].value_or<int64_t>(0));
            tile.days_growing = parse_uint8((*f_tbl)["days_growing"].value_or<int64_t>(0));
            tile.late_waterings = parse_uint8((*f_tbl)["late_waterings"].value_or<int64_t>(0));
            tile.days_ready = parse_uint8((*f_tbl)["days_ready"].value_or<int64_t>(0));
            save.farm_tiles.push_back(tile);
        }
    }

    if (const auto* animals_arr = tbl["animals"].as_array()) {
        for (const auto& node: *animals_arr) {
            const auto* a_tbl = node.as_table();
            if (!a_tbl)
                continue;
            AnimalSave animal;
            animal.type = parse_animal_type((*a_tbl)["type"].value_or<int64_t>(0));
            animal.days_since_product =
                    parse_uint8((*a_tbl)["days_since_product"].value_or<int64_t>(0));
            animal.pos_x = static_cast<float>((*a_tbl)["pos_x"].value_or<double>(0.0));
            animal.pos_y = static_cast<float>((*a_tbl)["pos_y"].value_or<double>(0.0));
            animal.zone_id = parse_uint16((*a_tbl)["zone_id"].value_or<int64_t>(0));
            if (animal.type == AnimalType::NONE) {
                continue;
            }
            save.animals.push_back(animal);
        }
    }

    if (const auto* chests_arr = tbl["chests"].as_array()) {
        for (const auto& node: *chests_arr) {
            const auto* c_tbl = node.as_table();
            if (!c_tbl)
                continue;
            ChestSave chest;
            chest.zone_id = parse_uint16((*c_tbl)["zone_id"].value_or<int64_t>(0));
            chest.tile_x = parse_uint16((*c_tbl)["tile_x"].value_or<int64_t>(0));
            chest.tile_y = parse_uint16((*c_tbl)["tile_y"].value_or<int64_t>(0));
            chest.object_id = parse_uint32((*c_tbl)["object_id"].value_or<int64_t>(0));
            if (const auto* slots_arr = (*c_tbl)["slots"].as_array()) {
                chest.slots = parse_slots(*slots_arr);
            }
            save.chests.push_back(std::move(chest));
        }
    }

    if (const auto* furniture_arr = tbl["furniture"].as_array()) {
        for (const auto& node: *furniture_arr) {
            const auto* f_tbl = node.as_table();
            if (!f_tbl)
                continue;
            FurnitureSave piece;
            piece.zone_id = parse_uint16((*f_tbl)["zone_id"].value_or<int64_t>(0));
            piece.tile_x = parse_uint16((*f_tbl)["tile_x"].value_or<int64_t>(0));
            piece.tile_y = parse_uint16((*f_tbl)["tile_y"].value_or<int64_t>(0));
            piece.object_id = parse_uint32((*f_tbl)["object_id"].value_or<int64_t>(0));
            piece.type = parse_item_type((*f_tbl)["type"].value_or<int64_t>(0));
            if (piece.type == ItemType::NONE)
                continue;
            save.furniture.push_back(std::move(piece));
        }
    }

    return save;
}

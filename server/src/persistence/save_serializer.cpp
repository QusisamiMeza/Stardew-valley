#include "save_serializer.h"

#include <sstream>
#include <stdexcept>

#include <toml++/toml.hpp>

std::string SaveSerializer::serialize(const GameSave& save) const {
    toml::table tbl;
    tbl.insert_or_assign("version", static_cast<int64_t>(save.version));
    tbl.insert_or_assign("game_name", save.game_name);
    tbl.insert_or_assign("map_id", save.map_id);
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

        toml::table app;
        app.insert_or_assign("hat", player.appearance.hat);
        app.insert_or_assign("hair", player.appearance.hair);
        app.insert_or_assign("shirt", player.appearance.shirt);
        app.insert_or_assign("pants", player.appearance.pants);
        p_tbl.insert_or_assign("appearance", std::move(app));

        toml::array inv_arr;
        for (const auto& slot: player.inventory) {
            toml::table s_tbl;
            s_tbl.insert_or_assign("type", static_cast<int64_t>(slot.type));
            s_tbl.insert_or_assign("quantity", static_cast<int64_t>(slot.quantity));
            s_tbl.insert_or_assign("quality", static_cast<int64_t>(slot.quality));
            inv_arr.push_back(std::move(s_tbl));
        }
        p_tbl.insert_or_assign("inventory", std::move(inv_arr));

        players_arr.push_back(std::move(p_tbl));
    }
    tbl.insert_or_assign("players", std::move(players_arr));

    toml::array farm_arr;
    for (const auto& tile: save.farm_tiles) {
        toml::table f_tbl;
        f_tbl.insert_or_assign("tile_x", static_cast<int64_t>(tile.tile_x));
        f_tbl.insert_or_assign("tile_y", static_cast<int64_t>(tile.tile_y));
        f_tbl.insert_or_assign("is_watered", tile.is_watered);
        f_tbl.insert_or_assign("crop", static_cast<int64_t>(tile.crop));
        f_tbl.insert_or_assign("growth_stage", static_cast<int64_t>(tile.growth_stage));
        farm_arr.push_back(std::move(f_tbl));
    }
    tbl.insert_or_assign("farm_tiles", std::move(farm_arr));

    std::ostringstream ss;
    ss << tbl;
    return ss.str();
}

GameSave SaveSerializer::deserialize(const std::string& toml_content) const {
    toml::table tbl = toml::parse(toml_content);

    int64_t version = tbl["version"].value_or<int64_t>(0);
    if (version != 1) {
        throw std::runtime_error("SaveSerializer: versión de save incompatible o desconocida");
    }

    GameSave save;
    save.version = static_cast<uint32_t>(version);
    save.game_name = tbl["game_name"].value_or("");
    save.map_id = tbl["map_id"].value_or("");
    save.owner_name = tbl["owner_name"].value_or("");
    save.multiplayer = tbl["multiplayer"].value_or(false);

    if (const auto* owner_app = tbl["owner_appearance"].as_table()) {
        save.owner_appearance.hat = static_cast<uint8_t>((*owner_app)["hat"].value_or(0));
        save.owner_appearance.hair = static_cast<uint8_t>((*owner_app)["hair"].value_or(0));
        save.owner_appearance.shirt = static_cast<uint8_t>((*owner_app)["shirt"].value_or(0));
        save.owner_appearance.pants = static_cast<uint8_t>((*owner_app)["pants"].value_or(0));
    }

    if (const auto* players_arr = tbl["players"].as_array()) {
        for (const auto& node: *players_arr) {
            const auto* p_tbl = node.as_table();
            if (!p_tbl)
                continue;
            PlayerSave p;
            p.name = (*p_tbl)["name"].value_or("");
            p.pos_x = static_cast<float>((*p_tbl)["pos_x"].value_or(0.0));
            p.pos_y = static_cast<float>((*p_tbl)["pos_y"].value_or(0.0));
            p.zone_id = static_cast<uint16_t>((*p_tbl)["zone_id"].value_or(0));
            p.facing = static_cast<Direction>((*p_tbl)["facing"].value_or(0));
            p.health_current = static_cast<uint16_t>((*p_tbl)["health_current"].value_or(0));
            p.health_max = static_cast<uint16_t>((*p_tbl)["health_max"].value_or(0));
            p.energy_current = static_cast<uint16_t>((*p_tbl)["energy_current"].value_or(0));
            p.energy_max = static_cast<uint16_t>((*p_tbl)["energy_max"].value_or(0));
            p.gold = static_cast<uint32_t>((*p_tbl)["gold"].value_or(0));
            p.equipped_slot = static_cast<uint8_t>((*p_tbl)["equipped_slot"].value_or(0));

            if (const auto* app = (*p_tbl)["appearance"].as_table()) {
                p.appearance.hat = static_cast<uint8_t>((*app)["hat"].value_or(0));
                p.appearance.hair = static_cast<uint8_t>((*app)["hair"].value_or(0));
                p.appearance.shirt = static_cast<uint8_t>((*app)["shirt"].value_or(0));
                p.appearance.pants = static_cast<uint8_t>((*app)["pants"].value_or(0));
            }

            if (const auto* inv_arr = (*p_tbl)["inventory"].as_array()) {
                for (const auto& inv_node: *inv_arr) {
                    const auto* s_tbl = inv_node.as_table();
                    if (!s_tbl)
                        continue;
                    InventorySlot slot;
                    slot.type = static_cast<ItemType>((*s_tbl)["type"].value_or(0));
                    slot.quantity = static_cast<uint8_t>((*s_tbl)["quantity"].value_or(0));
                    slot.quality = static_cast<uint8_t>((*s_tbl)["quality"].value_or(0));
                    p.inventory.push_back(slot);
                }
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
            tile.tile_x = static_cast<uint16_t>((*f_tbl)["tile_x"].value_or(0));
            tile.tile_y = static_cast<uint16_t>((*f_tbl)["tile_y"].value_or(0));
            tile.is_watered = (*f_tbl)["is_watered"].value_or(false);
            tile.crop = static_cast<CropType>((*f_tbl)["crop"].value_or(0));
            tile.growth_stage = static_cast<uint8_t>((*f_tbl)["growth_stage"].value_or(0));
            save.farm_tiles.push_back(tile);
        }
    }

    return save;
}

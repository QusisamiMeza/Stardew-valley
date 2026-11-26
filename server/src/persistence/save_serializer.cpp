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

[[noreturn]] void missing_key(const char* key) {
    throw std::runtime_error(std::string("SaveSerializer: falta la clave '") + key + "'");
}

// Todo lo que serialize escribe es obligatorio al leer. No hay compatibilidad
// con saves viejos: si falta una clave, el save se descarta.
template <typename Node>
int64_t require_int(const Node& node, const char* key) {
    // cppcheck-suppress legacyUninitvar
    const auto value = node[key].template value<int64_t>();
    if (!value) {
        missing_key(key);
    }
    return *value;
}

template <typename Node>
double require_double(const Node& node, const char* key) {
    // cppcheck-suppress legacyUninitvar
    const auto value = node[key].template value<double>();
    if (!value) {
        missing_key(key);
    }
    return *value;
}

template <typename Node>
std::string require_string(const Node& node, const char* key) {
    // cppcheck-suppress legacyUninitvar
    const auto value = node[key].template value<std::string>();
    if (!value) {
        missing_key(key);
    }
    return *value;
}

template <typename Node>
bool require_bool(const Node& node, const char* key) {
    // cppcheck-suppress legacyUninitvar
    const auto value = node[key].template value<bool>();
    if (!value) {
        missing_key(key);
    }
    return *value;
}

template <typename Node>
const toml::table& require_table(const Node& node, const char* key) {
    const auto* table = node[key].as_table();
    if (!table) {
        missing_key(key);
    }
    return *table;
}

template <typename Node>
const toml::array& require_array(const Node& node, const char* key) {
    const auto* array = node[key].as_array();
    if (!array) {
        missing_key(key);
    }
    return *array;
}

const toml::table& require_element_table(const toml::node& node) {
    const auto* table = node.as_table();
    if (!table) {
        throw std::runtime_error("SaveSerializer: elemento de array no es una tabla");
    }
    return *table;
}

// El fallback se usa solo si el numero esta fuera de rango (save corrupto),
// nunca para una clave ausente: esas las exigen los require_*.
uint8_t parse_uint8(int64_t val, uint8_t fallback = 0) {
    if (val < 0 || val > 255) {
        return fallback;
    }
    return static_cast<uint8_t>(val);
}

uint16_t parse_uint16(int64_t val, uint16_t fallback = 0) {
    if (val < 0 || val > 65535) {
        return fallback;
    }
    return static_cast<uint16_t>(val);
}

uint32_t parse_uint32(int64_t val, uint32_t fallback = 0) {
    if (val < 0 || static_cast<uint64_t>(val) > 4294967295ULL) {
        return fallback;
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

BundleType parse_bundle_type(int64_t val) {
    switch (val) {
        case static_cast<int64_t>(BundleType::CROPS):
            return BundleType::CROPS;
        case static_cast<int64_t>(BundleType::METALS):
            return BundleType::METALS;
        case static_cast<int64_t>(BundleType::ANIMAL_PRODUCTS):
            return BundleType::ANIMAL_PRODUCTS;
        case static_cast<int64_t>(BundleType::COMBAT):
            return BundleType::COMBAT;
        case static_cast<int64_t>(BundleType::MONEY):
            return BundleType::MONEY;
        default:
            throw std::runtime_error("SaveSerializer: tipo de bundle desconocido");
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
        const toml::table& s_tbl = require_element_table(node);
        InventorySlot slot;
        slot.type = parse_item_type(require_int(s_tbl, "type"));
        slot.quantity = parse_uint8(require_int(s_tbl, "quantity"));
        slot.quality = parse_uint8(require_int(s_tbl, "quality"));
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
    tbl.insert_or_assign("current_day", static_cast<int64_t>(save.current_day));
    tbl.insert_or_assign("robin_page", static_cast<int64_t>(save.robin_page));
    tbl.insert_or_assign("market_bonus_active", save.market_bonus_active);
    tbl.insert_or_assign("market_bonus_pending", save.market_bonus_pending);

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

    toml::array beds_arr;
    for (const auto& bed: save.beds) {
        toml::table b_tbl;
        b_tbl.insert_or_assign("owner", bed.owner);
        b_tbl.insert_or_assign("zone_id", static_cast<int64_t>(bed.zone_id));
        b_tbl.insert_or_assign("tile_x", static_cast<int64_t>(bed.tile_x));
        b_tbl.insert_or_assign("tile_y", static_cast<int64_t>(bed.tile_y));
        b_tbl.insert_or_assign("object_id", static_cast<int64_t>(bed.object_id));
        beds_arr.push_back(std::move(b_tbl));
    }
    tbl.insert_or_assign("beds", std::move(beds_arr));

    toml::array bundles_arr;
    for (const auto& bundle: save.bundles) {
        toml::table b_tbl;
        b_tbl.insert_or_assign("type", static_cast<int64_t>(bundle.type));
        b_tbl.insert_or_assign("completed", bundle.completed);
        b_tbl.insert_or_assign("reward_applied", bundle.reward_applied);
        b_tbl.insert_or_assign("donated_gold", static_cast<int64_t>(bundle.donated_gold));
        b_tbl.insert_or_assign("skeletons_completed", bundle.skeletons_completed);
        b_tbl.insert_or_assign("vampires_completed", bundle.vampires_completed);
        b_tbl.insert_or_assign("orcs_completed", bundle.orcs_completed);
        b_tbl.insert_or_assign("skull_completed", bundle.skull_completed);

        toml::array requirements_arr;
        for (const auto& requirement: bundle.requirements) {
            toml::table r_tbl;
            r_tbl.insert_or_assign("item_type", static_cast<int64_t>(requirement.item_type));
            r_tbl.insert_or_assign("donated", static_cast<int64_t>(requirement.donated));
            requirements_arr.push_back(std::move(r_tbl));
        }
        b_tbl.insert_or_assign("requirements", std::move(requirements_arr));

        bundles_arr.push_back(std::move(b_tbl));
    }
    tbl.insert_or_assign("bundles", std::move(bundles_arr));

    std::ostringstream ss;
    ss << tbl;
    return ss.str();
}

GameSave SaveSerializer::deserialize(const std::string& toml_content) const {
    toml::table tbl = toml::parse(toml_content);

    const int64_t version = require_int(tbl, "version");
    if (version != 1) {
        throw std::runtime_error("SaveSerializer: version de save incompatible o desconocida");
    }

    GameSave save;
    save.version = static_cast<uint32_t>(version);
    save.game_name = require_string(tbl, "game_name");
    save.invite_code = require_string(tbl, "invite_code");
    save.map_id = require_string(tbl, "map_id");
    save.owner_username = require_string(tbl, "owner_username");
    save.owner_name = require_string(tbl, "owner_name");
    save.multiplayer = require_bool(tbl, "multiplayer");
    save.current_day = std::max<uint8_t>(1, parse_uint8(require_int(tbl, "current_day"), 1));
    save.robin_page = parse_uint8(require_int(tbl, "robin_page"), 0);
    save.market_bonus_active = require_bool(tbl, "market_bonus_active");
    save.market_bonus_pending = require_bool(tbl, "market_bonus_pending");

    const toml::table& owner_app = require_table(tbl, "owner_appearance");
    save.owner_appearance.hat = parse_uint8(require_int(owner_app, "hat"));
    save.owner_appearance.hair = parse_uint8(require_int(owner_app, "hair"));
    save.owner_appearance.shirt = parse_uint8(require_int(owner_app, "shirt"));
    save.owner_appearance.pants = parse_uint8(require_int(owner_app, "pants"));

    for (const auto& node: require_array(tbl, "players")) {
        const toml::table& p_tbl = require_element_table(node);
        PlayerSave p;
        p.username = require_string(p_tbl, "username");
        p.name = require_string(p_tbl, "name");
        p.pos_x = static_cast<float>(require_double(p_tbl, "pos_x"));
        p.pos_y = static_cast<float>(require_double(p_tbl, "pos_y"));
        p.zone_id = parse_uint16(require_int(p_tbl, "zone_id"));
        p.facing = parse_direction(require_int(p_tbl, "facing"));
        p.health_max = std::max<uint16_t>(1, parse_uint16(require_int(p_tbl, "health_max"), 100));
        p.health_current = std::min(
                p.health_max, parse_uint16(require_int(p_tbl, "health_current"), p.health_max));
        p.energy_max = std::max<uint16_t>(1, parse_uint16(require_int(p_tbl, "energy_max"), 100));
        p.energy_current = std::min(
                p.energy_max, parse_uint16(require_int(p_tbl, "energy_current"), p.energy_max));
        p.gold = parse_gold(require_int(p_tbl, "gold"));
        p.equipped_slot = parse_uint8(require_int(p_tbl, "equipped_slot"));

        const toml::table& app = require_table(p_tbl, "appearance");
        p.appearance.hat = parse_uint8(require_int(app, "hat"));
        p.appearance.hair = parse_uint8(require_int(app, "hair"));
        p.appearance.shirt = parse_uint8(require_int(app, "shirt"));
        p.appearance.pants = parse_uint8(require_int(app, "pants"));

        p.inventory = parse_slots(require_array(p_tbl, "inventory"));
        save.players.push_back(std::move(p));
    }

    for (const auto& node: require_array(tbl, "farm_tiles")) {
        const toml::table& f_tbl = require_element_table(node);
        FarmTileSave tile;
        tile.tile_x = parse_uint16(require_int(f_tbl, "tile_x"));
        tile.tile_y = parse_uint16(require_int(f_tbl, "tile_y"));
        tile.waterings_today = parse_uint8(require_int(f_tbl, "waterings_today"));
        tile.crop = parse_crop_type(require_int(f_tbl, "crop"));
        tile.days_growing = parse_uint8(require_int(f_tbl, "days_growing"));
        tile.late_waterings = parse_uint8(require_int(f_tbl, "late_waterings"));
        tile.days_ready = parse_uint8(require_int(f_tbl, "days_ready"));
        save.farm_tiles.push_back(tile);
    }

    for (const auto& node: require_array(tbl, "animals")) {
        const toml::table& a_tbl = require_element_table(node);
        AnimalSave animal;
        animal.type = parse_animal_type(require_int(a_tbl, "type"));
        animal.days_since_product = parse_uint8(require_int(a_tbl, "days_since_product"));
        animal.pos_x = static_cast<float>(require_double(a_tbl, "pos_x"));
        animal.pos_y = static_cast<float>(require_double(a_tbl, "pos_y"));
        animal.zone_id = parse_uint16(require_int(a_tbl, "zone_id"));
        if (animal.type == AnimalType::NONE) {
            continue;
        }
        save.animals.push_back(animal);
    }

    for (const auto& node: require_array(tbl, "chests")) {
        const toml::table& c_tbl = require_element_table(node);
        ChestSave chest;
        chest.zone_id = parse_uint16(require_int(c_tbl, "zone_id"));
        chest.tile_x = parse_uint16(require_int(c_tbl, "tile_x"));
        chest.tile_y = parse_uint16(require_int(c_tbl, "tile_y"));
        chest.object_id = parse_uint32(require_int(c_tbl, "object_id"));
        chest.slots = parse_slots(require_array(c_tbl, "slots"));
        save.chests.push_back(std::move(chest));
    }

    for (const auto& node: require_array(tbl, "furniture")) {
        const toml::table& f_tbl = require_element_table(node);
        FurnitureSave piece;
        piece.zone_id = parse_uint16(require_int(f_tbl, "zone_id"));
        piece.tile_x = parse_uint16(require_int(f_tbl, "tile_x"));
        piece.tile_y = parse_uint16(require_int(f_tbl, "tile_y"));
        piece.object_id = parse_uint32(require_int(f_tbl, "object_id"));
        piece.type = parse_item_type(require_int(f_tbl, "type"));
        if (piece.type == ItemType::NONE)
            continue;
        save.furniture.push_back(std::move(piece));
    }

    for (const auto& node: require_array(tbl, "beds")) {
        const toml::table& b_tbl = require_element_table(node);
        BedSave bed;
        bed.owner = require_string(b_tbl, "owner");
        bed.zone_id = parse_uint16(require_int(b_tbl, "zone_id"));
        bed.tile_x = parse_uint16(require_int(b_tbl, "tile_x"));
        bed.tile_y = parse_uint16(require_int(b_tbl, "tile_y"));
        bed.object_id = parse_uint32(require_int(b_tbl, "object_id"));
        save.beds.push_back(std::move(bed));
    }

    for (const auto& node: require_array(tbl, "bundles")) {
        const toml::table& b_tbl = require_element_table(node);
        BundleSave bundle;
        bundle.type = parse_bundle_type(require_int(b_tbl, "type"));
        bundle.completed = require_bool(b_tbl, "completed");
        bundle.reward_applied = require_bool(b_tbl, "reward_applied");
        bundle.donated_gold = parse_uint32(require_int(b_tbl, "donated_gold"));
        bundle.skeletons_completed = require_bool(b_tbl, "skeletons_completed");
        bundle.vampires_completed = require_bool(b_tbl, "vampires_completed");
        bundle.orcs_completed = require_bool(b_tbl, "orcs_completed");
        bundle.skull_completed = require_bool(b_tbl, "skull_completed");

        for (const auto& requirement_node: require_array(b_tbl, "requirements")) {
            const toml::table& r_tbl = require_element_table(requirement_node);
            const ItemType item_type = parse_item_type(require_int(r_tbl, "item_type"));
            const uint32_t donated = parse_uint32(require_int(r_tbl, "donated"));
            if (item_type == ItemType::NONE || donated == 0) {
                continue;
            }
            bundle.requirements.push_back(BundleRequirementSave{item_type, donated});
        }

        save.bundles.push_back(std::move(bundle));
    }

    return save;
}

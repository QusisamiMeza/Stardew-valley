#include "world_map_data.h"

#include <toml++/toml.hpp>

#include "../../constants.h"

namespace {
std::map<ZoneType, SDL2pp::Point> read_points(const toml::table& root, const std::string& list,
                                              const std::string& x_key, const std::string& y_key) {
    std::map<ZoneType, SDL2pp::Point> points;
    const toml::array* entries = root[list].as_array();
    if (entries == nullptr) {
        return points;
    }
    for (const toml::node& node: *entries) {
        const toml::table* entry = node.as_table();
        ZoneType type;
        if (entry != nullptr &&
            zone_type_from_name((*entry)["zone"].value_or(std::string()), type)) {
            points.emplace(type,
                           SDL2pp::Point((*entry)[x_key].value_or(0), (*entry)[y_key].value_or(0)));
        }
    }
    return points;
}
}  // namespace

WorldMapData::WorldMapData(const std::string& map_name) {
    const std::string folder = "maps/" + map_name + "_utils/";
    try {
        const toml::table root = toml::parse_file(std::string(ASSETS_PATH) + "/" + folder +
                                                  map_name + "_mundo.toml");
        image = folder + root["image"].value_or(std::string());
        tile_size = root["tile_size"].value_or(0);
        zone_origins = read_points(root, "zones", "offset_x", "offset_y");
        interior_doors = read_points(root, "portals", "x", "y");
    } catch (const toml::parse_error&) {
        // El mapa no tiene imagen general
    }
}

const std::string& WorldMapData::image_path() const { return image; }

std::optional<SDL2pp::Point> WorldMapData::locate(ZoneType zone, float x, float y) const {
    const auto outdoor = zone_origins.find(zone);
    if (outdoor != zone_origins.end()) {
        return SDL2pp::Point(outdoor->second.x + static_cast<int>(x * tile_size),
                             outdoor->second.y + static_cast<int>(y * tile_size));
    }
    const auto door = interior_doors.find(zone);
    if (door != interior_doors.end()) {
        return door->second;
    }
    return std::nullopt;
}

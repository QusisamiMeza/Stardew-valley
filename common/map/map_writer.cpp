#include "map_writer.h"

#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <toml++/toml.hpp>

MapWriteError::MapWriteError(const std::string& message): std::runtime_error(message) {}

MapWriter::MapWriter() {}

void MapWriter::write(const Map& map, const std::string& path) const {
    const std::string contents = write_to_string(map);

    std::ofstream out(path);
    if (!out.is_open()) {
        throw MapWriteError("MapWriter: no se pudo abrir el archivo '" + path + "'");
    }

    out << contents;
    out.close();

    if (out.fail()) {
        throw MapWriteError("MapWriter: no se pudo escribir el archivo '" + path + "'");
    }
}

std::string MapWriter::write_to_string(const Map& map) const {
    toml::table root;
    root.insert("name", map.name());

    toml::array palette;
    const std::vector<Tile>& defs = map.palette();
    for (std::size_t i = 0; i < defs.size(); ++i) {
        toml::table entry;
        entry.insert("char", std::string(1, defs[i].glyph));
        entry.insert("id", defs[i].id);
        entry.insert("layer", std::string(tile_layer_name(defs[i].layer)));
        entry.insert("solid", defs[i].is_solid);
        entry.insert("asset_path", defs[i].asset_path);
        palette.push_back(std::move(entry));
    }
    root.insert("palette", std::move(palette));

    toml::array zones;
    const std::vector<Zone>& zone_list = map.zones();
    for (std::size_t i = 0; i < zone_list.size(); ++i) {
        const Zone& zone = zone_list[i];

        toml::array grid;
        for (uint16_t row = 0; row < zone.height(); ++row) {
            std::string line;
            line.reserve(zone.width());
            for (uint16_t column = 0; column < zone.width(); ++column) {
                line.push_back(zone.tile_at(column, row).glyph);
            }
            grid.push_back(line);
        }

        toml::array entities;
        const std::vector<EntitySpawn>& entity_list = zone.entities();
        for (std::size_t j = 0; j < entity_list.size(); ++j) {
            const EntitySpawn& entity = entity_list[j];
            toml::table entity_table;
            entity_table.insert("kind", std::string(entity_kind_name(entity.kind)));
            entity_table.insert("x", static_cast<double>(entity.x));
            entity_table.insert("y", static_cast<double>(entity.y));

            if (entity.kind == EntityKind::PORTAL) {
                entity_table.insert("target_zone", static_cast<int64_t>(entity.target_zone));
                entity_table.insert("target_x", static_cast<double>(entity.target_x));
                entity_table.insert("target_y", static_cast<double>(entity.target_y));
            }

            if (!entity.label.empty()) {
                entity_table.insert("label", entity.label);
            }

            if (!entity.asset_path.empty()) {
                entity_table.insert("asset_path", entity.asset_path);
            }

            entities.push_back(std::move(entity_table));
        }

        toml::table zone_table;
        zone_table.insert("id", static_cast<int64_t>(zone.id()));
        zone_table.insert("type", std::string(zone_type_name(zone.type())));
        zone_table.insert("level", static_cast<int64_t>(zone.dungeon_level()));
        zone_table.insert("width", static_cast<int64_t>(zone.width()));
        zone_table.insert("height", static_cast<int64_t>(zone.height()));
        zone_table.insert("tiles", std::move(grid));
        zone_table.insert("entities", std::move(entities));

        zones.push_back(std::move(zone_table));
    }
    root.insert("zones", std::move(zones));

    std::ostringstream out;
    out << root;
    return out.str();
}

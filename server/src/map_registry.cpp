#include "map_registry.h"

#include <filesystem>
#include <sstream>
#include <stdexcept>

#include "../../common/map/map_parser.h"
#include "../../common/map/map_validator.h"

MapRegistry::MapRegistry(const std::string& dir_path): maps_by_name() {
    const std::filesystem::path dir(dir_path);
    if (!std::filesystem::is_directory(dir)) {
        throw std::runtime_error("MapRegistry: no existe el directorio de mapas: " + dir_path);
    }

    std::size_t loaded_count = 0;
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".toml") {
            continue;
        }

        const std::string path = entry.path().string();
        Map map = MapParser().load(path);

        const std::vector<std::string> errors = MapValidator().validate(map);
        if (!errors.empty()) {
            throw std::runtime_error(describe_invalid(path, errors));
        }
        if (maps_by_name.count(map.name()) != 0) {
            throw std::runtime_error("MapRegistry: dos archivos de mapa se llaman igual: " + map.name());
        }

        maps_by_name.emplace(map.name(), std::move(map));
        ++loaded_count;
    }

    if (loaded_count == 0) {
        throw std::runtime_error("MapRegistry: no hay archivos .toml en: " + dir_path);
    }
}

const Map* MapRegistry::find(const std::string& name) const {
    const auto it = maps_by_name.find(name);
    if (it == maps_by_name.end()) {
        return nullptr;
    }

    return &it->second;
}

std::string MapRegistry::describe_invalid(const std::string& path, const std::vector<std::string>& errors) const {
    std::ostringstream message;
    message << "MapRegistry: mapa invalido (" << path << "):";
    for (const std::string& error : errors) {
        message << "\n  - " << error;
    }
    return message.str();
}

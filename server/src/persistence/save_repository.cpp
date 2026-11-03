#include "save_repository.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <utility>

SaveRepository::SaveRepository(std::string directory):
        dir_path(std::move(directory)), enabled(!dir_path.empty()), serializer() {
    if (enabled) {
        std::filesystem::create_directories(dir_path);
    }
}

bool SaveRepository::is_enabled() const { return enabled; }

std::string SaveRepository::to_hex(const std::string& input) {
    std::ostringstream ss;
    for (unsigned char c: input) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c);
    }
    return ss.str();
}

std::filesystem::path SaveRepository::file_path_for(const std::string& game_name) const {
    return dir_path / (to_hex(game_name) + ".toml");
}

void SaveRepository::save(const GameSave& save) const {
    if (!enabled)
        return;

    std::string content = serializer.serialize(save);
    std::filesystem::path final_path = file_path_for(save.game_name);
    std::filesystem::path temp_path = dir_path / (to_hex(save.game_name) + ".tmp");

    {
        std::ofstream file(temp_path, std::ios::trunc);
        if (!file.is_open()) {
            throw std::runtime_error(
                    "SaveRepository: no se pudo abrir archivo temporal para guardar");
        }
        file << content;
    }

    std::filesystem::rename(temp_path, final_path);
}

std::optional<GameSave> SaveRepository::load(const std::string& game_name) const {
    if (!enabled)
        return std::nullopt;

    std::filesystem::path path = file_path_for(game_name);
    if (!std::filesystem::exists(path)) {
        return std::nullopt;
    }

    std::ifstream file(path);
    if (!file.is_open()) {
        return std::nullopt;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    try {
        return serializer.deserialize(buffer.str());
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

bool SaveRepository::exists(const std::string& game_name) const {
    if (!enabled)
        return false;
    return std::filesystem::exists(file_path_for(game_name));
}

std::vector<GameSave> SaveRepository::list() const {
    std::vector<GameSave> result;
    if (!enabled || !std::filesystem::exists(dir_path)) {
        return result;
    }

    for (const auto& entry: std::filesystem::directory_iterator(dir_path)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".toml") {
            continue;
        }

        std::ifstream file(entry.path());
        if (!file.is_open())
            continue;

        std::stringstream buffer;
        buffer << file.rdbuf();

        try {
            result.push_back(serializer.deserialize(buffer.str()));
        } catch (const std::exception&) {
            // Se ignoran archivos dañados sin abortar el listado
        }
    }
    return result;
}

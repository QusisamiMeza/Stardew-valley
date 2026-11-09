#include "save_repository.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {
constexpr const char* SAVE_EXTENSION = ".toml";
}

SaveRepository::SaveRepository(std::string directory):
        dir_path(std::move(directory)), enabled(!dir_path.empty()), serializer() {
    if (enabled) {
        std::error_code ec;
        std::filesystem::create_directories(dir_path, ec);
        if (ec) {
            std::cerr << "SaveRepository: no se pudo crear el directorio de saves " << dir_path
                      << ": " << ec.message() << "\n";
        }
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
    if (game_name.empty()) {
        throw std::invalid_argument("SaveRepository: nombre de partida vacio");
    }
    return dir_path / (to_hex(game_name) + SAVE_EXTENSION);
}

void SaveRepository::save(const GameSave& save) const {
    if (!enabled)
        return;

    if (save.game_name.empty()) {
        throw std::invalid_argument("SaveRepository: no se puede guardar una partida sin nombre");
    }

    std::error_code ec;
    std::filesystem::create_directories(dir_path, ec);
    if (ec) {
        throw std::runtime_error("SaveRepository: no se pudo crear el directorio de saves: " +
                                 ec.message());
    }

    const std::string content = serializer.serialize(save);
    const std::filesystem::path final_path = file_path_for(save.game_name);

    static std::atomic<uint64_t> temp_counter{0};
    const std::filesystem::path temp_path =
            dir_path / (to_hex(save.game_name) + ".tmp." + std::to_string(++temp_counter));

    {
        std::ofstream file(temp_path, std::ios::trunc);
        if (!file.is_open()) {
            throw std::runtime_error("SaveRepository: no se pudo abrir archivo temporal: " +
                                     temp_path.string());
        }
        file << content;
        if (!file.good()) {
            file.close();
            std::error_code remove_ec;
            std::filesystem::remove(temp_path, remove_ec);
            throw std::runtime_error("SaveRepository: no se pudo escribir archivo temporal: " +
                                     temp_path.string());
        }
    }

    std::filesystem::rename(temp_path, final_path, ec);
    if (ec) {
        std::error_code remove_ec;
        std::filesystem::remove(temp_path, remove_ec);
        throw std::runtime_error("SaveRepository: no se pudo renombrar el save: " + ec.message());
    }
}

std::optional<GameSave> SaveRepository::load(const std::string& game_name) const {
    if (!enabled || game_name.empty())
        return std::nullopt;

    std::error_code ec;
    const std::filesystem::path path = file_path_for(game_name);
    if (!std::filesystem::exists(path, ec) || ec) {
        return std::nullopt;
    }

    std::ifstream file(path);
    if (!file.is_open()) {
        return std::nullopt;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    try {
        GameSave save = serializer.deserialize(buffer.str());
        if (save.game_name != game_name) {
            return std::nullopt;
        }
        return save;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

bool SaveRepository::exists(const std::string& game_name) const {
    if (!enabled || game_name.empty())
        return false;

    std::error_code ec;
    return std::filesystem::exists(file_path_for(game_name), ec) && !ec;
}

// TODO: indexar invite_code -> path para evitar leer todos los saves en cada join
// Es discutible porque es costoso y no se si valga la pena
std::optional<GameSave> SaveRepository::find_by_invite_code(
        const std::string& invite_code) const {
    if (!enabled || invite_code.empty())
        return std::nullopt;

    std::vector<GameSave> saved = list();
    auto it = std::find_if(saved.begin(), saved.end(), [&invite_code](const GameSave& save) {
        return save.invite_code == invite_code;
    });
    if (it == saved.end())
        return std::nullopt;

    return std::move(*it);
}

bool SaveRepository::has_invite_code(const std::string& invite_code) const {
    return find_by_invite_code(invite_code).has_value();
}

std::vector<GameSave> SaveRepository::list() const {
    std::vector<GameSave> result;
    if (!enabled)
        return result;

    std::error_code ec;
    if (!std::filesystem::is_directory(dir_path, ec) || ec) {
        return result;
    }

    std::filesystem::directory_iterator it(dir_path, ec);
    const std::filesystem::directory_iterator end;
    for (; !ec && it != end; it.increment(ec)) {
        const std::filesystem::directory_entry& entry = *it;

        std::error_code file_ec;
        if (!entry.is_regular_file(file_ec) || file_ec) {
            continue;
        }
        if (entry.path().extension() != SAVE_EXTENSION) {
            continue;
        }

        std::ifstream file(entry.path());
        if (!file.is_open()) {
            continue;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();

        try {
            GameSave save = serializer.deserialize(buffer.str());
            if (save.game_name.empty()) {
                continue;
            }
            if (to_hex(save.game_name) != entry.path().stem().string()) {
                std::cerr << "SaveRepository: ignoro " << entry.path()
                          << " (el nombre interno no coincide con el archivo)\n";
                continue;
            }
            result.push_back(std::move(save));
        } catch (const std::exception&) {}
    }
    return result;
}

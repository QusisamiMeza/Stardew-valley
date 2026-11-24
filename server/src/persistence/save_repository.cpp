#include "save_repository.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <fstream>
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

std::filesystem::path SaveRepository::file_path_for(const std::string& game_name) const {
    if (game_name.empty() || game_name.find('/') != std::string::npos ||
        game_name.find('\\') != std::string::npos || game_name.find("..") != std::string::npos) {
        throw std::invalid_argument("SaveRepository: nombre de partida vacio o invalido");
    }
    return dir_path / (game_name + SAVE_EXTENSION);
}

void SaveRepository::ensure_directory_exists() const {
    std::error_code ec;
    std::filesystem::create_directories(dir_path, ec);
    if (ec) {
        throw std::runtime_error("SaveRepository: no se pudo crear el directorio de saves: " +
                                 ec.message());
    }
}

void SaveRepository::write_file_atomically(const std::filesystem::path& target_path,
                                           const std::string& content) const {
    // Generador de sufijo unico para evitar colisiones si se guarda muy rapido
    static std::atomic<uint64_t> temp_counter{0};
    const std::filesystem::path temp_path =
            dir_path / (target_path.stem().string() + ".tmp." + std::to_string(++temp_counter));

    // Escribimos al archivo temporal
    std::ofstream file(temp_path, std::ios::trunc);
    if (!file.is_open()) {
        throw std::runtime_error("SaveRepository: no se pudo abrir archivo temporal: " +
                                 temp_path.string());
    }

    file << content;
    const bool write_ok = file.good();
    file.close();  // Cerramos explicitamente antes de renombrar

    if (!write_ok) {
        std::error_code remove_ec;
        std::filesystem::remove(temp_path, remove_ec);
        throw std::runtime_error("SaveRepository: no se pudo escribir archivo temporal: " +
                                 temp_path.string());
    }

    // Renombrado atomico al archivo definitivo
    std::error_code rename_ec;
    std::filesystem::rename(temp_path, target_path, rename_ec);
    if (rename_ec) {
        std::error_code remove_ec;
        std::filesystem::remove(temp_path, remove_ec);
        throw std::runtime_error("SaveRepository: no se pudo renombrar el save: " +
                                 rename_ec.message());
    }
}

std::optional<std::string> SaveRepository::read_file_content(
        const std::filesystem::path& path) const {
    std::ifstream file(path);
    if (!file.is_open()) {
        return std::nullopt;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

std::optional<GameSave> SaveRepository::try_load_file(const std::filesystem::path& path) const {
    const auto content = read_file_content(path);
    if (!content) {
        return std::nullopt;
    }

    try {
        GameSave save = serializer.deserialize(*content);
        if (save.game_name.empty()) {
            return std::nullopt;
        }
        // Validamos que el nombre guardado coincida con el nombre del archivo
        if (save.game_name != path.stem().string()) {
            std::cerr << "SaveRepository: ignoro " << path
                      << " (el nombre interno no coincide con el archivo)\n";
            return std::nullopt;
        }
        return save;
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

void SaveRepository::save(const GameSave& save) const {
    if (!enabled)
        return;

    if (save.game_name.empty()) {
        throw std::invalid_argument("SaveRepository: no se puede guardar una partida sin nombre");
    }

    ensure_directory_exists();
    const std::string content = serializer.serialize(save);
    write_file_atomically(file_path_for(save.game_name), content);
}

std::optional<GameSave> SaveRepository::load(const std::string& game_name) const {
    if (!enabled || game_name.empty())
        return std::nullopt;

    try {
        return try_load_file(file_path_for(game_name));
    } catch (const std::invalid_argument&) {
        return std::nullopt;
    }
}

bool SaveRepository::exists(const std::string& game_name) const {
    if (!enabled || game_name.empty())
        return false;

    try {
        std::error_code ec;
        return std::filesystem::is_regular_file(file_path_for(game_name), ec) && !ec;
    } catch (const std::invalid_argument&) {
        return false;
    }
}

std::optional<GameSave> SaveRepository::find_by_invite_code(const std::string& invite_code) const {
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

        if (auto maybe_save = try_load_file(entry.path())) {
            result.push_back(std::move(*maybe_save));
        }
    }
    return result;
}

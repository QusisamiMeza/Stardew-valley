#ifndef SAVE_REPOSITORY_H
#define SAVE_REPOSITORY_H

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "game_save.h"
#include "save_serializer.h"

class SaveRepository {
public:
    explicit SaveRepository(std::string directory);

    bool is_enabled() const;
    void save(const GameSave& save) const;
    std::optional<GameSave> load(const std::string& game_name) const;
    bool exists(const std::string& game_name) const;
    std::optional<GameSave> find_by_invite_code(const std::string& invite_code) const;
    bool has_invite_code(const std::string& invite_code) const;
    std::vector<GameSave> list() const;

    SaveRepository(const SaveRepository&) = delete;
    SaveRepository& operator=(const SaveRepository&) = delete;

private:
    std::filesystem::path dir_path;
    bool enabled;
    SaveSerializer serializer;

    std::filesystem::path file_path_for(const std::string& game_name) const;
    static std::string to_hex(const std::string& input);
};

#endif  // SAVE_REPOSITORY_H

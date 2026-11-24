#include "persistence/save_repository.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <unistd.h>

#include "persistence/save_serializer.h"

namespace {

GameSave make_save(const std::string& game_name) {
    GameSave save;
    save.game_name = game_name;
    save.map_id = "default";
    save.owner_username = "alice";
    save.owner_name = "alice";
    save.multiplayer = false;

    PlayerSave player;
    player.username = "alice";
    player.name = "alice";
    player.gold = 123;
    save.players.push_back(player);

    FarmTileSave tile;
    tile.tile_x = 2;
    tile.tile_y = 3;
    tile.waterings_today = 2;
    tile.crop = CropType::POTATO;
    tile.days_growing = 1;
    save.farm_tiles.push_back(tile);

    AnimalSave animal;
    animal.type = AnimalType::COW;
    animal.days_since_product = 1;
    save.animals.push_back(animal);
    return save;
}

void write_file(const std::filesystem::path& path, const std::string& content) {
    std::ofstream file(path, std::ios::trunc);
    ASSERT_TRUE(file.is_open());
    file << content;
}

}  // namespace

class SaveRepositoryTest: public ::testing::Test {
protected:
    void SetUp() override {
        static uint32_t counter = 0;
        dir = std::filesystem::temp_directory_path() /
              ("stardew_saves_" + std::to_string(::getpid()) + "_" + std::to_string(++counter));
        std::filesystem::remove_all(dir);
    }

    void TearDown() override { std::filesystem::remove_all(dir); }

    std::filesystem::path dir;
};

TEST_F(SaveRepositoryTest, SaveRejectsEmptyGameName) {
    SaveRepository repo(dir.string());

    GameSave save = make_save("");
    EXPECT_THROW(repo.save(save), std::invalid_argument);

    EXPECT_FALSE(std::filesystem::exists(dir / ".toml"));
    EXPECT_FALSE(repo.exists(""));
    EXPECT_FALSE(repo.load("").has_value());
}

TEST_F(SaveRepositoryTest, SaveRejectsInvalidGameNames) {
    SaveRepository repo(dir.string());

    EXPECT_THROW(repo.save(make_save("../../escape")), std::invalid_argument);
    EXPECT_THROW(repo.save(make_save("sub/dir")), std::invalid_argument);
    EXPECT_THROW(repo.save(make_save("back\\slash")), std::invalid_argument);

    EXPECT_FALSE(repo.exists("../../escape"));
    EXPECT_FALSE(repo.load("../../escape").has_value());
}

TEST_F(SaveRepositoryTest, SaveRecreatesDeletedDirectory) {
    SaveRepository repo(dir.string());
    ASSERT_TRUE(std::filesystem::exists(dir));

    // Simula que alguien borro saves/ con el server corriendo.
    std::filesystem::remove_all(dir);
    ASSERT_FALSE(std::filesystem::exists(dir));

    EXPECT_NO_THROW(repo.save(make_save("granja")));

    EXPECT_TRUE(std::filesystem::exists(dir));
    EXPECT_TRUE(std::filesystem::exists(dir / "granja.toml"));
    EXPECT_TRUE(repo.exists("granja"));
}

TEST_F(SaveRepositoryTest, LoadRejectsMismatchedContent) {
    SaveRepository repo(dir.string());
    ASSERT_NO_THROW(repo.save(make_save("granja")));

    // Copia el contenido valido a otro nombre de archivo: el nombre interno
    // ya no coincide con la identidad del archivo.
    const SaveSerializer serializer;
    write_file(dir / "otro.toml", serializer.serialize(make_save("granja")));

    EXPECT_FALSE(repo.load("otro").has_value());

    // Y el save original sigue cargando.
    auto original = repo.load("granja");
    ASSERT_TRUE(original.has_value());
    EXPECT_EQ(original->game_name, "granja");
}

TEST_F(SaveRepositoryTest, ListIgnoresDotTomlCorruptAndMismatchedFiles) {
    SaveRepository repo(dir.string());
    ASSERT_NO_THROW(repo.save(make_save("granja")));

    const SaveSerializer serializer;

    // 1. El archivo fantasma que generaba el bug: nombre interno vacio.
    write_file(dir / ".toml", serializer.serialize(make_save("")));

    // 2. Un archivo .toml con basura que no parsea.
    write_file(dir / "roto.toml", "esto no es un save\n");

    // 3. Un archivo cuyo nombre interno no coincide con su nombre de archivo.
    write_file(dir / "mentiroso.toml", serializer.serialize(make_save("granja")));

    // 4. Archivos que no son saves.
    write_file(dir / "notas.txt", "hola");
    write_file(dir / "granja.tmp.1", serializer.serialize(make_save("granja")));

    std::vector<GameSave> saves;
    ASSERT_NO_THROW(saves = repo.list());

    ASSERT_EQ(saves.size(), 1u);
    EXPECT_EQ(saves[0].game_name, "granja");
}

TEST_F(SaveRepositoryTest, ListIsEmptyWhenDirectoryWasDeleted) {
    SaveRepository repo(dir.string());
    ASSERT_NO_THROW(repo.save(make_save("granja")));

    std::filesystem::remove_all(dir);

    std::vector<GameSave> saves;
    EXPECT_NO_THROW(saves = repo.list());
    EXPECT_TRUE(saves.empty());
}

TEST_F(SaveRepositoryTest, FindsSaveByInviteCode) {
    SaveRepository repo(dir.string());
    GameSave save = make_save("granja");
    save.invite_code = "K8X2P9";

    ASSERT_NO_THROW(repo.save(save));

    const auto found = repo.find_by_invite_code("K8X2P9");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(found->game_name, "granja");
    EXPECT_TRUE(repo.has_invite_code("K8X2P9"));
    EXPECT_FALSE(repo.has_invite_code("OTRO01"));
    EXPECT_FALSE(repo.find_by_invite_code("").has_value());
}

TEST_F(SaveRepositoryTest, RoundTripPreservesData) {
    SaveRepository repo(dir.string());
    const GameSave original = make_save("granja");

    ASSERT_NO_THROW(repo.save(original));

    auto restored = repo.load("granja");
    ASSERT_TRUE(restored.has_value());
    EXPECT_EQ(restored->game_name, original.game_name);
    EXPECT_EQ(restored->map_id, original.map_id);
    EXPECT_EQ(restored->owner_name, original.owner_name);
    EXPECT_EQ(restored->multiplayer, original.multiplayer);

    ASSERT_EQ(restored->players.size(), 1u);
    EXPECT_EQ(restored->players[0].name, "alice");
    EXPECT_EQ(restored->players[0].gold, 123u);

    ASSERT_EQ(restored->farm_tiles.size(), 1u);
    EXPECT_EQ(restored->farm_tiles[0].crop, CropType::POTATO);

    ASSERT_EQ(restored->animals.size(), 1u);
    EXPECT_EQ(restored->animals[0].type, AnimalType::COW);
    EXPECT_EQ(restored->animals[0].days_since_product, 1u);
}

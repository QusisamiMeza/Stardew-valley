#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "map/map.h"
#include "map/map_parser.h"
#include "map/map_validator.h"
#include "map_registry.h"

// Los helpers viven como miembros del fixture (sin namespace ni static).
class MapTest : public ::testing::Test {
protected:
    MapParser parser;
    MapValidator validator;

    std::string default_map_path() const { return std::string(TEST_MAPS_DIR) + "/default.toml"; }

    std::filesystem::path write_temp_map(const std::string& contents) const {
        const std::filesystem::path path =
                std::filesystem::temp_directory_path() / "stardew_test_map.toml";
        std::ofstream out(path);
        out << contents;
        return path;
    }

    // Mapa minimo valido: granja con cama y spawn, pueblo con un NPC y
    // mazmorra de 10 niveles enlazados por portales.
    Map make_minimal_valid_map() const {
        Map map("test");

        Zone farm(0, ZoneType::FARM, 0, 4, 4);
        farm.add_entity(EntitySpawn{EntityKind::BED, 1.5f, 1.5f, 0, 0.0f, 0.0f, ""});
        farm.add_entity(EntitySpawn{EntityKind::SPAWN_POINT, 2.5f, 2.5f, 0, 0.0f, 0.0f, ""});
        farm.add_entity(EntitySpawn{EntityKind::PORTAL, 3.5f, 3.5f, 1, 1.5f, 1.5f, ""});
        map.add_zone(farm);

        Zone town(1, ZoneType::TOWN, 0, 4, 4);
        town.add_entity(EntitySpawn{EntityKind::NPC, 1.5f, 1.5f, 0, 0.0f, 0.0f, "pierre"});
        town.add_entity(EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, 0, 3.5f, 3.5f, ""});
        map.add_zone(town);

        for (uint8_t level = 1; level <= 10; ++level) {
            const uint16_t id = static_cast<uint16_t>(1 + level);
            const uint16_t previous_zone = static_cast<uint16_t>(id - 1);
            const uint16_t next_zone = static_cast<uint16_t>(id + 1);
            Zone dungeon(id, ZoneType::DUNGEON, level, 4, 4);
            dungeon.add_entity(
                    EntitySpawn{EntityKind::PORTAL, 1.5f, 1.5f, previous_zone, 2.0f, 2.0f, ""});
            if (level < 10) {
                dungeon.add_entity(
                        EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, next_zone, 1.5f, 1.5f, ""});
            }
            map.add_zone(dungeon);
        }
        return map;
    }

    bool has_error_containing(const std::vector<std::string>& errors, const std::string& fragment) const {
        for (std::size_t i = 0; i < errors.size(); ++i) {
            if (errors[i].find(fragment) != std::string::npos) {
                return true;
            }
        }
        return false;
    }
};

TEST_F(MapTest, SolidityMatchesLegend) {
    EXPECT_TRUE(tile_is_solid(TileType::WATER));
    EXPECT_TRUE(tile_is_solid(TileType::WALL));
    EXPECT_TRUE(tile_is_solid(TileType::TREE));
    EXPECT_FALSE(tile_is_solid(TileType::GRASS));
    EXPECT_FALSE(tile_is_solid(TileType::PATH));
    EXPECT_FALSE(tile_is_solid(TileType::FLOOR));
}

TEST_F(MapTest, OutOfBoundsCountsAsSolid) {
    Zone zone(0, ZoneType::FARM, 0, 4, 4);

    EXPECT_TRUE(zone.is_solid_at(0, 0) == false);  // pasto por defecto
    EXPECT_TRUE(zone.is_solid_at(4, 0));           // fuera del ancho
    EXPECT_TRUE(zone.is_solid_at(0, 4));           // fuera del alto
}

TEST_F(MapTest, ContainsChecksTileBounds) {
    Zone zone(0, ZoneType::FARM, 0, 4, 4);

    EXPECT_TRUE(zone.contains(0.0f, 0.0f));
    EXPECT_TRUE(zone.contains(3.9f, 3.9f));
    EXPECT_FALSE(zone.contains(4.0f, 2.0f));
    EXPECT_FALSE(zone.contains(-0.1f, 2.0f));
}

TEST_F(MapTest, FindEntityReturnsFirstOfKind) {
    Zone zone(0, ZoneType::FARM, 0, 4, 4);
    zone.add_entity(EntitySpawn{EntityKind::BED, 1.0f, 1.0f, 0, 0.0f, 0.0f, ""});
    zone.add_entity(EntitySpawn{EntityKind::PORTAL, 2.0f, 2.0f, 1, 1.0f, 1.0f, ""});

    const EntitySpawn* bed = zone.find_entity(EntityKind::BED);
    ASSERT_NE(bed, nullptr);
    EXPECT_FLOAT_EQ(bed->x, 1.0f);

    EXPECT_EQ(zone.find_entity(EntityKind::NPC), nullptr);
}

TEST_F(MapTest, LoadsDefaultMap) {
    const Map map = parser.load(default_map_path());

    EXPECT_EQ(map.name(), "Valle por defecto");
    ASSERT_EQ(map.zones().size(), 12u);

    const Zone* farm = map.farm_zone();
    ASSERT_NE(farm, nullptr);
    EXPECT_EQ(farm->id(), 0);
    EXPECT_EQ(farm->width(), 16);
    EXPECT_EQ(farm->height(), 16);
    EXPECT_EQ(farm->tile_at(0, 0), TileType::TREE);
    EXPECT_EQ(farm->tile_at(5, 5), TileType::GRASS);
    EXPECT_EQ(farm->tile_at(3, 3), TileType::WATER);

    const EntitySpawn* bed = farm->find_entity(EntityKind::BED);
    ASSERT_NE(bed, nullptr);
    EXPECT_FLOAT_EQ(bed->x, 5.5f);
    EXPECT_FLOAT_EQ(bed->y, 5.5f);

    const EntitySpawn* spawn = farm->find_entity(EntityKind::SPAWN_POINT);
    ASSERT_NE(spawn, nullptr);
    EXPECT_FLOAT_EQ(spawn->x, 8.5f);

    const EntitySpawn* portal = farm->find_entity(EntityKind::PORTAL);
    ASSERT_NE(portal, nullptr);
    EXPECT_EQ(portal->target_zone, 1);
    EXPECT_FLOAT_EQ(portal->target_x, 6.5f);
}

TEST_F(MapTest, DefaultMapHasAllDungeonLevels) {
    const Map map = parser.load(default_map_path());

    std::vector<bool> level_seen(11, false);
    std::size_t dungeon_count = 0;
    const std::vector<Zone>& zones = map.zones();
    for (std::size_t i = 0; i < zones.size(); ++i) {
        if (zones[i].type() != ZoneType::DUNGEON) {
            continue;
        }
        ++dungeon_count;
        level_seen[zones[i].dungeon_level()] = true;
    }

    EXPECT_EQ(dungeon_count, 10u);
    for (std::size_t level = 1; level <= 10; ++level) {
        EXPECT_TRUE(level_seen[level]) << "falta el nivel " << level;
    }
}

TEST_F(MapTest, DefaultMapHasAllMerchants) {
    const Map map = parser.load(default_map_path());

    const Zone* town = map.find_zone(1);
    ASSERT_NE(town, nullptr);
    EXPECT_EQ(town->type(), ZoneType::TOWN);

    std::size_t npc_count = 0;
    const std::vector<EntitySpawn>& entities = town->entities();
    for (std::size_t i = 0; i < entities.size(); ++i) {
        if (entities[i].kind == EntityKind::NPC) {
            ++npc_count;
        }
    }
    EXPECT_EQ(npc_count, 4u);
}

TEST_F(MapTest, MissingFileThrows) {
    EXPECT_THROW(parser.load("/no/existe/mapa.toml"), MapParseError);
}

TEST_F(MapTest, BrokenTomlThrows) {
    const std::filesystem::path path = write_temp_map("name = [roto");
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, MissingZonesThrows) {
    const std::filesystem::path path = write_temp_map("name = \"vacio\"\n");
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, MissingWidthThrows) {
    const std::string contents =
            "name = \"x\"\n"
            "[[zones]]\n"
            "id = 0\n"
            "type = \"farm\"\n"
            "height = 1\n"
            "tiles = [\".\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, UnknownTileCharThrows) {
    const std::string contents =
            "name = \"x\"\n"
            "[[zones]]\n"
            "id = 0\n"
            "type = \"farm\"\n"
            "width = 1\n"
            "height = 1\n"
            "tiles = [\"X\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, RowLengthMismatchThrows) {
    const std::string contents =
            "name = \"x\"\n"
            "[[zones]]\n"
            "id = 0\n"
            "type = \"farm\"\n"
            "width = 2\n"
            "height = 1\n"
            "tiles = [\".\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, UnknownEntityTypeThrows) {
    const std::string contents =
            "name = \"x\"\n"
            "[[zones]]\n"
            "id = 0\n"
            "type = \"farm\"\n"
            "width = 1\n"
            "height = 1\n"
            "tiles = [\".\"]\n"
            "[[zones.entities]]\n"
            "kind = \"helicopero\"\n"
            "x = 0.5\n"
            "y = 0.5\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, ValidMapHasNoErrors) {
    const std::vector<std::string> errors = validator.validate(make_minimal_valid_map());
    EXPECT_TRUE(errors.empty());
}

TEST_F(MapTest, DefaultMapIsValid) {
    const std::vector<std::string> errors = validator.validate(parser.load(default_map_path()));
    EXPECT_TRUE(errors.empty());
}

TEST_F(MapTest, EmptyMapIsInvalid) {
    const std::vector<std::string> errors = validator.validate(Map("vacio"));
    EXPECT_TRUE(has_error_containing(errors, "ninguna zona"));
}

TEST_F(MapTest, MissingFarmIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones().erase(map.zones().begin());

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "granja"));
}

TEST_F(MapTest, FarmWithoutBedOrSpawnIsInvalid) {
    Map map = make_minimal_valid_map();
    Zone farm(0, ZoneType::FARM, 0, 4, 4);
    map.zones()[0] = farm;

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "cama"));
    EXPECT_TRUE(has_error_containing(errors, "aparicion"));
}

TEST_F(MapTest, MissingTownIsInvalid) {
    Map map("sin pueblo");
    map.add_zone(Zone(0, ZoneType::FARM, 0, 4, 4));

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "pueblo"));
}

TEST_F(MapTest, TownWithoutNpcsIsInvalid) {
    Map map = make_minimal_valid_map();
    // Reemplazo el pueblo por uno sin NPCs (solo conserva el portal de vuelta).
    Zone town(1, ZoneType::TOWN, 0, 4, 4);
    town.add_entity(EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, 0, 3.5f, 3.5f, ""});
    map.zones()[1] = town;

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "NPC"));
}

TEST_F(MapTest, WrongDungeonLevelCountIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones().pop_back();  // 9 niveles en vez de 10

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "9 niveles"));
}

TEST_F(MapTest, MissingDungeonLevelIsInvalid) {
    Map map = make_minimal_valid_map();
    // Cambiar el nivel 7 por el 77: se pierde el 7 y el 77 sobra.
    map.zones()[8] = Zone(8, ZoneType::DUNGEON, 77, 4, 4);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "falta el nivel 7"));
}

TEST_F(MapTest, RepeatedDungeonLevelIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[8] = Zone(8, ZoneType::DUNGEON, 3, 4, 4);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "repiten el nivel 3"));
}

TEST_F(MapTest, PortalToUnknownZoneIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[0].add_entity(EntitySpawn{EntityKind::PORTAL, 1.0f, 1.0f, 999, 1.0f, 1.0f, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "zona inexistente 999"));
}

// Un portal cuyo destino cae fuera de la grilla de la zona destino es invalido.
TEST_F(MapTest, PortalToOutOfBoundsTargetIsInvalid) {
    Map map = make_minimal_valid_map();
    // El pueblo (id 1) es 4x4: la coordenada (10, 10) no cae dentro.
    map.zones()[0].add_entity(EntitySpawn{EntityKind::PORTAL, 1.0f, 1.0f, 1, 10.0f, 10.0f, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "no caminable"));
}

// Un portal cuyo destino cae sobre un tile solido (pared) es invalido.
TEST_F(MapTest, PortalToSolidTargetIsInvalid) {
    Map map = make_minimal_valid_map();
    // El pueblo (id 1) es 4x4: marco el tile (2, 2) como pared.
    map.zones()[1].set_tile(2, 2, TileType::WALL);
    map.zones()[0].add_entity(EntitySpawn{EntityKind::PORTAL, 1.0f, 1.0f, 1, 2.0f, 2.0f, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "no caminable"));
}

// El registry indexa por nombre de archivo sin extension (stem), no por el
// titulo descriptivo de adentro del .toml.
TEST_F(MapTest, RegistryKeysByFileStem) {
    const MapRegistry registry(TEST_MAPS_DIR);

    ASSERT_NE(registry.find("default"), nullptr);
    EXPECT_EQ(registry.find("default")->name(), "Valle por defecto");
    // El titulo descriptivo NO es clave.
    EXPECT_EQ(registry.find("Valle por defecto"), nullptr);
}

TEST_F(MapTest, RepeatedZoneIdsAreInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[1] = Zone(0, ZoneType::TOWN, 0, 4, 4);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "repiten el id 0"));
}

TEST_F(MapTest, NpcWithoutNameIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[1].add_entity(EntitySpawn{EntityKind::NPC, 1.0f, 1.0f, 0, 0.0f, 0.0f, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "no tiene nombre"));
}

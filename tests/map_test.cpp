#include "map/map.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "map/map_parser.h"
#include "map/map_validator.h"
#include "map/map_writer.h"
#include "map/zone.h"

#include "default_map_zones.h"
#include "map_registry.h"

using default_map::ZONE_BARN;
using default_map::ZONE_COMMUNITY_CENTER;
using default_map::ZONE_DUNGEON_ENTRANCE;
using default_map::ZONE_DUNGEON_LEVEL_1;
using default_map::ZONE_FARM;
using default_map::ZONE_HOUSE;
using default_map::ZONE_TOWN;

constexpr std::string_view GLYPH_POOL =
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-~^*!:;+()@%&?";

// Los helpers viven como miembros del fixture (sin namespace ni static).
class MapTest: public ::testing::Test {
protected:
    MapParser parser;
    MapValidator validator;
    MapWriter writer;

    std::string default_map_path() const { return std::string(TEST_MAPS_DIR) + "/default.toml"; }

    std::filesystem::path write_temp_map(const std::string& contents) const {
        const std::filesystem::path path =
                std::filesystem::temp_directory_path() / "stardew_test_map.toml";
        std::ofstream out(path);
        out << contents;
        return path;
    }

    // Id de la zona de un nivel de la mazmorra (1 a 10), con los mismos ids que default.toml
    uint16_t level_id(uint8_t level) const {
        return static_cast<uint16_t>(ZONE_DUNGEON_LEVEL_1 + level - 1);
    }

    // Mapa minimo valido, con los mismos ids que default.toml (en el vector, la posicion de cada
    // zona es su id): granja con spawn, casa con la cama y granero conectados con la granja,
    // pueblo con los 4 comerciantes, centro comunitario con sus 5 sets conectado con el pueblo, y
    // la mazmorra: entrada (nivel 0) conectada con el pueblo y niveles 1 a 10, cada uno con su
    // portal next, su exit y un cofre.
    Map make_minimal_valid_map() const {
        Map map("test");

        Zone farm(ZONE_FARM, ZoneType::FARM, 0, 4, 4);
        farm.add_entity(EntitySpawn{EntityKind::SPAWN_POINT, 2.5f, 2.5f, 0, 0.0f, 0.0f,
                                    PLAYER_SPAWN_LABEL, ""});
        farm.add_entity(EntitySpawn{EntityKind::PORTAL, 3.5f, 3.5f, ZONE_TOWN, 1.5f, 1.5f, "", ""});
        farm.add_entity(EntitySpawn{EntityKind::PORTAL, 0.5f, 0.5f, ZONE_BARN, 1.5f, 1.5f, "", ""});
        farm.add_entity(
                EntitySpawn{EntityKind::PORTAL, 1.5f, 0.5f, ZONE_HOUSE, 2.5f, 1.5f, "", ""});
        map.add_zone(farm);

        Zone house(ZONE_HOUSE, ZoneType::HOUSE, 0, 4, 4);
        house.add_entity(EntitySpawn{EntityKind::BED, 1.5f, 1.5f, 0, 0.0f, 0.0f, "", ""});
        house.add_entity(
                EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, ZONE_FARM, 1.5f, 3.5f, "", ""});
        map.add_zone(house);

        Zone barn(ZONE_BARN, ZoneType::BARN, 0, 4, 4);
        barn.add_entity(EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, ZONE_FARM, 0.5f, 3.5f, "", ""});
        map.add_zone(barn);

        Zone town(ZONE_TOWN, ZoneType::TOWN, 0, 4, 4);
        town.add_entity(
                EntitySpawn{EntityKind::NPC, 1.5f, 1.5f, 0, 0.0f, 0.0f, MERCHANT_PIERRE_LABEL, ""});
        town.add_entity(
                EntitySpawn{EntityKind::NPC, 1.5f, 0.5f, 0, 0.0f, 0.0f, MERCHANT_MARNIE_LABEL, ""});
        town.add_entity(
                EntitySpawn{EntityKind::NPC, 2.5f, 0.5f, 0, 0.0f, 0.0f, MERCHANT_CLINT_LABEL, ""});
        town.add_entity(
                EntitySpawn{EntityKind::NPC, 0.5f, 1.5f, 0, 0.0f, 0.0f, MERCHANT_ROBIN_LABEL, ""});
        town.add_entity(EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, ZONE_FARM, 3.5f, 3.5f, "", ""});
        town.add_entity(EntitySpawn{EntityKind::PORTAL, 0.5f, 0.5f, ZONE_DUNGEON_ENTRANCE, 1.5f,
                                    1.5f, "", ""});
        town.add_entity(EntitySpawn{EntityKind::PORTAL, 3.5f, 0.5f, ZONE_COMMUNITY_CENTER, 1.5f,
                                    2.5f, "", ""});
        map.add_zone(town);

        Zone community_center(ZONE_COMMUNITY_CENTER, ZoneType::COMMUNITY_CENTER, 0, 4, 4);
        community_center.add_entity(
                EntitySpawn{EntityKind::PORTAL, 1.5f, 3.5f, ZONE_TOWN, 3.5f, 1.5f, "", ""});
        for (std::size_t i = 0; i < BUNDLE_LABELS.size(); ++i) {
            // Fila de arriba (4 celdas) y el quinto debajo del primero
            const float x = 0.5f + static_cast<float>(i % 4);
            const float y = 0.5f + static_cast<float>(i / 4);
            community_center.add_entity(
                    EntitySpawn{EntityKind::BUNDLE, x, y, 0, 0.0f, 0.0f, BUNDLE_LABELS[i], ""});
        }
        map.add_zone(community_center);

        Zone entrance(ZONE_DUNGEON_ENTRANCE, ZoneType::DUNGEON, DUNGEON_ENTRANCE_LEVEL, 4, 4);
        entrance.add_entity(
                EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, ZONE_TOWN, 0.5f, 3.5f, "", ""});
        entrance.add_entity(EntitySpawn{EntityKind::PORTAL, 3.5f, 3.5f, level_id(1), 1.5f, 2.5f,
                                        PORTAL_NEXT_LABEL, ""});
        map.add_zone(entrance);

        for (uint8_t level = 1; level <= 10; ++level) {
            const uint16_t next_zone = level < 10 ? level_id(level + 1) : ZONE_DUNGEON_ENTRANCE;
            // 4x6: las dos filas de abajo dejan lugar a los lanzallamas
            Zone dungeon(level_id(level), ZoneType::DUNGEON, level, 4, 6);
            dungeon.add_entity(EntitySpawn{EntityKind::PORTAL, 1.5f, 1.5f, ZONE_DUNGEON_ENTRANCE,
                                           1.5f, 1.5f, PORTAL_EXIT_LABEL, ""});
            dungeon.add_entity(EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, next_zone, 1.5f, 2.5f,
                                           PORTAL_NEXT_LABEL, ""});
            dungeon.add_entity(
                    EntitySpawn{EntityKind::CHEST, 0.5f, 3.5f, 0, 0.0f, 0.0f, CHEST_LABEL, ""});
            // MIN_ENEMY_SPAWNS_PER_LEVEL (4) spawns de enemigos en celdas libres
            for (const auto& [x, y]: {std::pair{0.5f, 0.5f}, std::pair{3.5f, 0.5f},
                                      std::pair{3.5f, 1.5f}, std::pair{2.5f, 3.5f}}) {
                dungeon.add_entity(EntitySpawn{EntityKind::SPAWN_POINT, x, y, 0, 0.0f, 0.0f,
                                               ENEMY_SPAWN_LABEL, ""});
            }
            // MIN_TRAPS_PER_TYPE_PER_LEVEL (2) de cada tipo: lanzallamas sobre las paredes de
            // (0, 5) y (1, 5) disparando hacia arriba, a (0, 4) y (1, 4), y pinches en celdas
            // libres
            for (float x: {0.5f, 1.5f}) {
                dungeon.add_entity(EntitySpawn{EntityKind::TRAP, x, 5.5f, 0, 0.0f, 0.0f,
                                               TRAP_FLAMETHROWER_UP_LABEL, ""});
            }
            for (const auto& [x, y]: {std::pair{0.5f, 2.5f}, std::pair{3.5f, 3.5f}}) {
                dungeon.add_entity(
                        EntitySpawn{EntityKind::TRAP, x, y, 0, 0.0f, 0.0f, TRAP_SPIKES_LABEL, ""});
            }
            map.add_zone(dungeon);
        }

        // Las paredes de los lanzallamas (la zona tiene la paleta del mapa recién al agregarla)
        const uint16_t wall = map.add_tile(Tile{"dungeon_wall", TileLayer::WALL, true, "", "DW"});
        for (uint8_t level = 1; level <= 10; ++level) {
            Zone& dungeon = *map.find_zone(level_id(level));
            dungeon.set_tile(0, 5, TileLayer::WALL, wall);
            dungeon.set_tile(1, 5, TileLayer::WALL, wall);
        }
        return map;
    }

    // Agrega count camas a la casa en celdas libres (sin la cama, el portal ni su llegada)
    void add_beds(Map& map, std::size_t count) const {
        Zone& house = *map.find_zone(ZONE_HOUSE);
        const std::vector<std::pair<int, int>> taken = {{1, 1}, {2, 2}, {2, 1}};
        for (int y = 0; y < house.height() && count > 0; ++y) {
            for (int x = 0; x < house.width() && count > 0; ++x) {
                if (std::find(taken.begin(), taken.end(), std::pair{x, y}) != taken.end()) {
                    continue;
                }
                house.add_entity(
                        EntitySpawn{EntityKind::BED, x + 0.5f, y + 0.5f, 0, 0.0f, 0.0f, "", ""});
                --count;
            }
        }
    }

    void erase_zone(Map& map, uint16_t zone_id) const {
        std::erase_if(map.zones(), [zone_id](const Zone& zone) { return zone.id() == zone_id; });
    }

    bool has_error_containing(const std::vector<std::string>& errors,
                              const std::string& fragment) const {
        return std::any_of(errors.begin(), errors.end(), [&fragment](const std::string& error) {
            return error.find(fragment) != std::string::npos;
        });
    }
};

// La paleta del mapa declara la solidez de cada tile: no hay ninguna tabla
// de tiles en el codigo del server.
TEST_F(MapTest, SolidityComesFromTheMapFile) {
    const Map map = parser.load(default_map_path());

    const Zone* farm = map.farm_zone();
    ASSERT_NE(farm, nullptr);

    EXPECT_TRUE(farm->tile_at(0, 0, TileLayer::FOREGROUND).is_solid);   // arbol del borde
    EXPECT_TRUE(farm->tile_at(3, 3, TileLayer::BACKGROUND).is_solid);   // agua
    EXPECT_FALSE(farm->tile_at(5, 5, TileLayer::BACKGROUND).is_solid);  // pasto
    EXPECT_FALSE(farm->tile_at(8, 8, TileLayer::BACKGROUND).is_solid);  // camino
}

TEST_F(MapTest, TileAtReturnsTheDeclaredTile) {
    const Map map = parser.load(default_map_path());

    const Zone* farm = map.farm_zone();
    ASSERT_NE(farm, nullptr);

    EXPECT_EQ(farm->tile_at(0, 0, TileLayer::FOREGROUND).id, "tree");
    EXPECT_EQ(farm->tile_at(0, 0, TileLayer::FOREGROUND).layer, TileLayer::FOREGROUND);
    EXPECT_EQ(farm->tile_at(5, 5, TileLayer::BACKGROUND).id, "grass");
    EXPECT_EQ(farm->tile_at(5, 5, TileLayer::BACKGROUND).layer, TileLayer::BACKGROUND);
    EXPECT_EQ(farm->tile_at(3, 3, TileLayer::BACKGROUND).id, "water");
}

TEST_F(MapTest, PaletteDeclaresEveryTile) {
    const Map map = parser.load(default_map_path());

    const std::vector<Tile>& palette = map.palette();
    ASSERT_EQ(palette.size(), 11u);

    EXPECT_EQ(map.tile_index_of("grass"), 0);
    EXPECT_EQ(map.tile_index_of("water"), 4);
    EXPECT_EQ(map.tile_index_of("arbol"), -1);

    const Tile& grass = palette[0];
    EXPECT_EQ(grass.id, "grass");
    EXPECT_EQ(grass.layer, TileLayer::BACKGROUND);
    EXPECT_FALSE(grass.is_solid);
    EXPECT_EQ(grass.asset_path, "ground/ground1.png");

    const Tile& tree = palette[8];
    EXPECT_EQ(tree.id, "tree");
    EXPECT_EQ(tree.layer, TileLayer::FOREGROUND);
    EXPECT_TRUE(tree.is_solid);
}

TEST_F(MapTest, PaletteIsSharedByEveryZone) {
    const Map map = parser.load(default_map_path());

    ASSERT_FALSE(map.zones().empty());
    for (const Zone& zone: map.zones()) {
        EXPECT_EQ(zone.palette().size(), map.palette().size());
        EXPECT_EQ(zone.tile_index_of("tree"), map.tile_index_of("tree"));
    }
}

TEST_F(MapTest, EntityAssetPathIsParsed) {
    const Map map = parser.load(default_map_path());

    const Zone* town = map.find_zone(ZONE_TOWN);
    ASSERT_NE(town, nullptr);

    const std::vector<EntitySpawn>& entities = town->entities();
    ASSERT_FALSE(entities.empty());

    bool found_pierre = false;
    for (std::size_t i = 0; i < entities.size(); ++i) {
        if (entities[i].kind == EntityKind::NPC && entities[i].label == "pierre") {
            found_pierre = true;
            EXPECT_EQ(entities[i].asset_path, "town/NPCs/NPC_Pierre.png");
        }
    }
    EXPECT_TRUE(found_pierre);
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
    zone.add_entity(EntitySpawn{EntityKind::BED, 1.0f, 1.0f, 0, 0.0f, 0.0f, "", ""});
    zone.add_entity(EntitySpawn{EntityKind::PORTAL, 2.0f, 2.0f, 1, 1.0f, 1.0f, "", ""});

    const EntitySpawn* bed = zone.find_entity(EntityKind::BED);
    ASSERT_NE(bed, nullptr);
    EXPECT_FLOAT_EQ(bed->x, 1.0f);

    EXPECT_EQ(zone.find_entity(EntityKind::NPC), nullptr);
}

// La celda de una entidad es su posicion truncada (floor), como la usa el server.
TEST_F(MapTest, FindEntityAtUsesTheEntityCell) {
    Zone zone(0, ZoneType::FARM, 0, 4, 4);
    zone.add_entity(EntitySpawn{EntityKind::PORTAL, 2.5f, 1.5f, 1, 1.5f, 1.5f, "", ""});
    zone.add_entity(EntitySpawn{EntityKind::BED, 2.5f, 1.5f, 0, 0.0f, 0.0f, "", ""});

    const EntitySpawn* portal = zone.find_entity_at(EntityKind::PORTAL, 2, 1);
    ASSERT_NE(portal, nullptr);
    EXPECT_EQ(portal->kind, EntityKind::PORTAL);

    const EntitySpawn* bed = zone.find_entity_at(EntityKind::BED, 2, 1);
    ASSERT_NE(bed, nullptr);
    EXPECT_EQ(bed->kind, EntityKind::BED);

    EXPECT_EQ(zone.find_entity_at(EntityKind::PORTAL, 1, 2), nullptr);
    EXPECT_EQ(zone.find_entity_at(EntityKind::NPC, 2, 1), nullptr);
}

TEST_F(MapTest, RemoveEntityAtRemovesOnlyThatEntity) {
    Zone zone(0, ZoneType::FARM, 0, 4, 4);
    zone.add_entity(EntitySpawn{EntityKind::BED, 0.5f, 0.5f, 0, 0.0f, 0.0f, "", ""});
    zone.add_entity(EntitySpawn{EntityKind::PORTAL, 1.5f, 1.5f, 1, 1.5f, 1.5f, "", ""});
    zone.add_entity(EntitySpawn{EntityKind::SPAWN_POINT, 2.5f, 2.5f, 0, 0.0f, 0.0f, "", ""});

    EXPECT_TRUE(zone.remove_entity_at(EntityKind::PORTAL, 1, 1));

    ASSERT_EQ(zone.entities().size(), 2u);
    EXPECT_EQ(zone.entities()[0].kind, EntityKind::BED);
    EXPECT_EQ(zone.entities()[1].kind, EntityKind::SPAWN_POINT);

    EXPECT_FALSE(zone.remove_entity_at(EntityKind::PORTAL, 1, 1));
    EXPECT_FALSE(zone.remove_entity_at(EntityKind::BED, 2, 2));
    EXPECT_EQ(zone.entities().size(), 2u);
}

// Agregar un tile a la paleta no cambia el indice de los que ya estaban, asi
// que la grilla de las zonas sigue valida.
TEST_F(MapTest, AddingTileKeepsTheIndices) {
    Map map = make_minimal_valid_map();

    const uint16_t grass = map.add_tile(Tile{"grass", TileLayer::BACKGROUND, false, "", ".."});
    const uint16_t wall = map.add_tile(Tile{"wall", TileLayer::FOREGROUND, true, "", "##"});

    EXPECT_NE(grass, wall);
    EXPECT_EQ(map.tile_index_of("grass"), grass);
    EXPECT_EQ(map.tile_index_of("wall"), wall);
    EXPECT_TRUE(map.zones()[ZONE_FARM].is_solid_at(0, 0) == false);
}

// Un tile que ya existe se actualiza en su mismo indice (asi el editor puede
// togglear la solidez sin romper la grilla).
TEST_F(MapTest, AddingTheSameTileUpdatesItInPlace) {
    Map map = make_minimal_valid_map();

    const uint16_t first = map.add_tile(Tile{"wall", TileLayer::FOREGROUND, true, "", "##"});
    const uint16_t again = map.add_tile(Tile{"wall", TileLayer::FOREGROUND, false, "", "##"});

    EXPECT_EQ(first, again);
    EXPECT_FALSE(map.palette()[first].is_solid);
}

// Si el char pedido ya lo usa otro tile, se asigna uno libre.
TEST_F(MapTest, DuplicateGlyphGetsAFreeOne) {
    Map map = make_minimal_valid_map();

    const uint16_t first = map.add_tile(Tile{"wall", TileLayer::FOREGROUND, true, "", "##"});
    const uint16_t second = map.add_tile(Tile{"rock", TileLayer::FOREGROUND, true, "", "##"});

    EXPECT_NE(first, second);
    EXPECT_NE(map.palette()[first].glyph, map.palette()[second].glyph);
}

// Con glifos de un caracter la paleta no podia superar los caracteres de GLYPH_POOL: con dos
// caracteres por glifo entran muchos mas tiles, todos con glifos distintos.
TEST_F(MapTest, MoreTilesThanGlyphPoolGetUniqueGlyphs) {
    Map map = make_minimal_valid_map();
    const std::size_t tile_count = GLYPH_POOL.size() * 3;

    for (std::size_t i = 0; i < tile_count; ++i) {
        map.add_tile(Tile{"tile_" + std::to_string(i), TileLayer::BACKGROUND, false, "", ""});
    }

    std::set<std::string> glyphs;
    for (const Tile& tile: map.palette()) {
        EXPECT_EQ(tile.glyph.size(), GLYPH_WIDTH);
        glyphs.insert(tile.glyph);
    }
    EXPECT_EQ(glyphs.size(), map.palette().size());
}

// Un mapa con mas tiles que caracteres de GLYPH_POOL se guarda y se vuelve a leer igual.
TEST_F(MapTest, ManyTilesSurviveWritingAndReadingBack) {
    Map map = make_minimal_valid_map();
    Zone& farm = *map.find_zone(ZONE_FARM);
    std::vector<uint16_t> indices;
    for (std::size_t i = 0; i < GLYPH_POOL.size() * 2; ++i) {
        indices.push_back(map.add_tile(
                Tile{"tile_" + std::to_string(i), TileLayer::BACKGROUND, false, "", ""}));
    }
    // Las ultimas celdas usan los tiles con indice mas alto, los que necesitan dos caracteres
    for (uint16_t y = 0; y < farm.height(); ++y) {
        for (uint16_t x = 0; x < farm.width(); ++x) {
            farm.set_tile(x, y, TileLayer::BACKGROUND,
                          indices[indices.size() - 1 - (y * farm.width() + x)]);
        }
    }

    const std::filesystem::path path =
            std::filesystem::temp_directory_path() / "stardew_test_many_tiles.toml";
    writer.write(map, path.string());
    const Map reloaded = parser.load(path.string());

    const Zone& before = *map.find_zone(ZONE_FARM);
    const Zone& after = *reloaded.find_zone(ZONE_FARM);
    for (uint16_t y = 0; y < before.height(); ++y) {
        for (uint16_t x = 0; x < before.width(); ++x) {
            EXPECT_EQ(after.tile_at(x, y, TileLayer::BACKGROUND).id,
                      before.tile_at(x, y, TileLayer::BACKGROUND).id);
        }
    }
}

// Cada glifo de la paleta tiene que medir GLYPH_WIDTH caracteres.
TEST_F(MapTest, SingleCharGlyphThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "[[palette]]\n"
                                 "char = \".\"\n"
                                 "id = \"grass\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "width = 1\n"
                                 "height = 1\n"
                                 "ground = [\".\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

// Las zonas dungeon tienen que tener respectivo nivel.
TEST_F(MapTest, DungeonWithoutLevelThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "[[palette]]\n"
                                 "char = \"..\"\n"
                                 "id = \"grass\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"dungeon\"\n"
                                 "width = 1\n"
                                 "height = 1\n"
                                 "ground = [\"..\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

// En las zonas que no son dungeon, 'level' se ignora.
TEST_F(MapTest, LevelOutsideDungeonIsIgnored) {
    const std::string contents = "name = \"x\"\n"
                                 "[[palette]]\n"
                                 "char = \"..\"\n"
                                 "id = \"grass\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "level = 5\n"
                                 "width = 1\n"
                                 "height = 1\n"
                                 "ground = [\"..\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    const Map map = parser.load(path.string());
    EXPECT_EQ(map.find_zone(0)->dungeon_level(), 0);
}

// El writer solo escribe 'level' en las zonas dungeon (el mapa minimo tiene 11: entrada y
// niveles 1 a 10).
TEST_F(MapTest, WriterOnlyWritesLevelForDungeons) {
    const std::filesystem::path path =
            std::filesystem::temp_directory_path() / "stardew_test_levels.toml";
    writer.write(make_minimal_valid_map(), path.string());

    std::ifstream in(path);
    std::size_t level_lines = 0;
    for (std::string line; std::getline(in, line);) {
        if (line.find("level =") != std::string::npos) {
            ++level_lines;
        }
    }
    EXPECT_EQ(level_lines, 11u);
}

TEST_F(MapTest, LoadsDefaultMap) {
    const Map map = parser.load(default_map_path());

    EXPECT_EQ(map.name(), "Valle por defecto");
    ASSERT_EQ(map.zones().size(), 16u);

    const Zone* farm = map.farm_zone();
    ASSERT_NE(farm, nullptr);
    EXPECT_EQ(farm->id(), 0);
    EXPECT_EQ(farm->width(), 16);
    EXPECT_EQ(farm->height(), 16);
    EXPECT_EQ(farm->tile_at(0, 0, TileLayer::FOREGROUND).id, "tree");
    EXPECT_EQ(farm->tile_at(5, 5, TileLayer::BACKGROUND).id, "grass");
    EXPECT_EQ(farm->tile_at(3, 3, TileLayer::BACKGROUND).id, "water");

    const Zone* house = map.find_zone(ZONE_HOUSE);
    ASSERT_NE(house, nullptr);
    EXPECT_EQ(house->type(), ZoneType::HOUSE);
    const EntitySpawn* bed = house->find_entity(EntityKind::BED);
    ASSERT_NE(bed, nullptr);
    EXPECT_FLOAT_EQ(bed->x, 5.5f);
    EXPECT_FLOAT_EQ(bed->y, 2.5f);

    const EntitySpawn* spawn = farm->find_entity(EntityKind::SPAWN_POINT);
    ASSERT_NE(spawn, nullptr);
    EXPECT_EQ(spawn->label, PLAYER_SPAWN_LABEL);
    EXPECT_FLOAT_EQ(spawn->x, 8.5f);

    const EntitySpawn* portal = farm->find_entity(EntityKind::PORTAL);
    ASSERT_NE(portal, nullptr);
    EXPECT_EQ(portal->target_zone, 3);  // el pueblo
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

    EXPECT_EQ(dungeon_count, 11u);  // entrada (nivel 0) y niveles 1 a 10
    for (std::size_t level = 0; level <= 10; ++level) {
        EXPECT_TRUE(level_seen[level]) << "falta el nivel " << level;
    }
}

TEST_F(MapTest, DefaultMapHasAllMerchants) {
    const Map map = parser.load(default_map_path());

    const Zone* town = map.find_zone(ZONE_TOWN);
    ASSERT_NE(town, nullptr);
    EXPECT_EQ(town->type(), ZoneType::TOWN);

    std::size_t npc_count = 0;
    const std::vector<EntitySpawn>& entities = town->entities();
    npc_count = static_cast<std::size_t>(std::count_if(
            entities.begin(), entities.end(),
            [](const EntitySpawn& entity) { return entity.kind == EntityKind::NPC; }));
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

// Sin paleta el mapa no dice que tiles usa: el parser lo rechaza.
TEST_F(MapTest, MissingPaletteThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "width = 1\n"
                                 "height = 1\n"
                                 "ground = [\"..\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, EmptyPaletteThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "palette = []\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "width = 1\n"
                                 "height = 1\n"
                                 "ground = [\"..\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

// Dos tiles con el mismo char no se distinguen en la grilla.
TEST_F(MapTest, DuplicateGlyphInPaletteThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "[[palette]]\n"
                                 "char = \"..\"\n"
                                 "id = \"grass\"\n"
                                 "[[palette]]\n"
                                 "char = \"..\"\n"
                                 "id = \"dirt\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "width = 1\n"
                                 "height = 1\n"
                                 "ground = [\"..\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, DuplicateIdInPaletteThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "[[palette]]\n"
                                 "char = \"..\"\n"
                                 "id = \"grass\"\n"
                                 "[[palette]]\n"
                                 "char = \",,\"\n"
                                 "id = \"grass\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "width = 1\n"
                                 "height = 1\n"
                                 "ground = [\"..\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, UnknownLayerThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "[[palette]]\n"
                                 "char = \"..\"\n"
                                 "id = \"grass\"\n"
                                 "layer = \"cielo\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "width = 1\n"
                                 "height = 1\n"
                                 "ground = [\"..\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, MissingWidthThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "[[palette]]\n"
                                 "char = \"..\"\n"
                                 "id = \"grass\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "height = 1\n"
                                 "ground = [\"..\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, UnknownTileCharThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "[[palette]]\n"
                                 "char = \"..\"\n"
                                 "id = \"grass\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "width = 1\n"
                                 "height = 1\n"
                                 "ground = [\"XX\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, RowLengthMismatchThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "[[palette]]\n"
                                 "char = \"..\"\n"
                                 "id = \"grass\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "width = 2\n"
                                 "height = 1\n"
                                 "ground = [\"..\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

TEST_F(MapTest, UnknownEntityTypeThrows) {
    const std::string contents = "name = \"x\"\n"
                                 "[[palette]]\n"
                                 "char = \"..\"\n"
                                 "id = \"grass\"\n"
                                 "[[zones]]\n"
                                 "id = 0\n"
                                 "type = \"farm\"\n"
                                 "width = 1\n"
                                 "height = 1\n"
                                 "ground = [\"..\"]\n"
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

TEST_F(MapTest, MissingHouseIsInvalid) {
    Map map = make_minimal_valid_map();
    erase_zone(map, ZONE_HOUSE);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors,
                                     "granja 0: tiene que tener una zona casa y el mapa tiene 0"));
}

TEST_F(MapTest, HouseWithoutBedIsInvalid) {
    Map map = make_minimal_valid_map();
    map.find_zone(ZONE_HOUSE)->remove_entity_at(EntityKind::BED, 1, 1);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "casa 1: falta la cama"));
}

// La casa admite hasta MAX_BEDS_PER_MAP camas, una por jugador.
TEST_F(MapTest, MaximumBedsIsValid) {
    Map map = make_minimal_valid_map();
    add_beds(map, MAX_BEDS_PER_MAP - 1);

    EXPECT_TRUE(validator.validate(map).empty());
    EXPECT_EQ(map.max_players(), MAX_BEDS_PER_MAP);
}

TEST_F(MapTest, TooManyBedsIsInvalid) {
    Map map = make_minimal_valid_map();
    add_beds(map, MAX_BEDS_PER_MAP - 1);

    EXPECT_THROW(add_beds(map, 1), EntityLimitError);
}

TEST_F(MapTest, BedOutsideHouseIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_FARM].add_entity(
            EntitySpawn{EntityKind::BED, 1.5f, 1.5f, 0, 0.0f, 0.0f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "granja 0: la cama solo puede ir en la casa"));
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
    Zone town(ZONE_TOWN, ZoneType::TOWN, 0, 4, 4);
    town.add_entity(EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, 0, 3.5f, 3.5f, "", ""});
    map.zones()[ZONE_TOWN] = town;

    const std::vector<std::string> errors = validator.validate(map);
    for (const std::string& merchant: MERCHANT_LABELS) {
        EXPECT_TRUE(has_error_containing(errors, "falta el comerciante '" + merchant + "'"));
    }
}

TEST_F(MapTest, MissingMerchantIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_TOWN].remove_entity_at(EntityKind::NPC, 2, 0);  // clint

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "pueblo 3: falta el comerciante 'clint'"));
}

TEST_F(MapTest, RepeatedMerchantIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_TOWN].add_entity(
            EntitySpawn{EntityKind::NPC, 3.5f, 2.5f, 0, 0.0f, 0.0f, MERCHANT_ROBIN_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "pueblo 3: tiene 2 comerciantes 'robin'"));
}

TEST_F(MapTest, WrongDungeonLevelCountIsInvalid) {
    Map map = make_minimal_valid_map();
    erase_zone(map, level_id(10));  // nivel 10: quedan 9 niveles

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "9 niveles"));
}

TEST_F(MapTest, MissingDungeonLevelIsInvalid) {
    Map map = make_minimal_valid_map();
    // Cambiar el nivel 7 por el 77: se pierde el 7 y el 77 sobra.
    map.zones()[level_id(7)] = Zone(level_id(7), ZoneType::DUNGEON, 77, 4, 4);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "falta el nivel 7"));
}

TEST_F(MapTest, RepeatedDungeonLevelIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[level_id(7)] = Zone(level_id(7), ZoneType::DUNGEON, 3, 4, 4);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "repiten el nivel 3"));
}

TEST_F(MapTest, MissingDungeonEntranceIsInvalid) {
    Map map = make_minimal_valid_map();
    erase_zone(map, ZONE_DUNGEON_ENTRANCE);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "falta la entrada (nivel 0)"));
}

TEST_F(MapTest, DungeonLevelWithoutNextIsInvalid) {
    Map map = make_minimal_valid_map();
    map.find_zone(level_id(4))->remove_entity_at(EntityKind::PORTAL, 2, 2);  // next del nivel 4

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "mazmorra nivel 4: falta el portal next"));
}

TEST_F(MapTest, RepeatedExitPortalIsInvalid) {
    Map map = make_minimal_valid_map();
    map.find_zone(level_id(4))
            ->add_entity(EntitySpawn{EntityKind::PORTAL, 3.5f, 0.5f, ZONE_DUNGEON_ENTRANCE, 1.5f,
                                     1.5f, PORTAL_EXIT_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "mazmorra nivel 4: tiene 2 portales exit"));
}

TEST_F(MapTest, ExitPortalToNextLevelIsInvalid) {
    Map map = make_minimal_valid_map();
    Zone& level4 = *map.find_zone(level_id(4));
    level4.remove_entity_at(EntityKind::PORTAL, 1, 1);  // exit del nivel 4
    level4.add_entity(EntitySpawn{EntityKind::PORTAL, 1.5f, 1.5f, level_id(5), 1.5f, 2.5f,
                                  PORTAL_EXIT_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "el portal exit tiene que llevar a la entrada"));
}

TEST_F(MapTest, TownPortalToDungeonLevelIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_TOWN].add_entity(
            EntitySpawn{EntityKind::PORTAL, 3.5f, 0.5f, level_id(1), 1.5f, 2.5f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors,
                                     "lleva a mazmorra 6 pero esas zonas no se pueden conectar"));
}

TEST_F(MapTest, DungeonEntranceWithoutExitToTownIsInvalid) {
    Map map = make_minimal_valid_map();
    map.find_zone(ZONE_DUNGEON_ENTRANCE)
            ->remove_entity_at(EntityKind::PORTAL, 2, 2);  // salida al pueblo

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "mazmorra nivel 0: falta la salida al pueblo"));
}

TEST_F(MapTest, DungeonLevelWithoutChestIsInvalid) {
    Map map = make_minimal_valid_map();
    map.find_zone(level_id(4))->remove_entity_at(EntityKind::CHEST, 0, 3);  // cofre del nivel 4

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "mazmorra nivel 4: tiene que tener al menos 1 cofre"));
}

TEST_F(MapTest, DungeonLevelWithTooManyChestsIsInvalid) {
    Map map = make_minimal_valid_map();
    Zone& level4 = *map.find_zone(level_id(4));
    for (float x: {0.5f, 1.5f, 2.5f}) {
        level4.add_entity(EntitySpawn{EntityKind::CHEST, x, 0.5f, 0, 0.0f, 0.0f, CHEST_LABEL, ""});
    }

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(
            has_error_containing(errors, "mazmorra nivel 4: tiene 4 cofres pero el maximo es 3"));
}

TEST_F(MapTest, ChestInDungeonEntranceIsInvalid) {
    Map map = make_minimal_valid_map();
    map.find_zone(ZONE_DUNGEON_ENTRANCE)
            ->add_entity(
                    EntitySpawn{EntityKind::CHEST, 0.5f, 3.5f, 0, 0.0f, 0.0f, CHEST_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "los cofres solo van en los niveles 1 a 10"));
}

TEST_F(MapTest, ChestInTownIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_TOWN].add_entity(
            EntitySpawn{EntityKind::CHEST, 3.5f, 3.5f, 0, 0.0f, 0.0f, CHEST_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(
            has_error_containing(errors, "pueblo 3: los cofres solo van en los niveles 1 a 10"));
}

TEST_F(MapTest, ChestSurvivesWritingAndReadingBack) {
    const std::filesystem::path path =
            std::filesystem::temp_directory_path() / "stardew_test_chests.toml";
    writer.write(make_minimal_valid_map(), path.string());
    const Map reloaded = parser.load(path.string());

    const EntitySpawn* chest = reloaded.find_zone(level_id(1))->find_entity(EntityKind::CHEST);
    ASSERT_NE(chest, nullptr);
    EXPECT_EQ(chest->label, CHEST_LABEL);
}

TEST_F(MapTest, MissingCommunityCenterIsInvalid) {
    Map map = make_minimal_valid_map();
    erase_zone(map, ZONE_COMMUNITY_CENTER);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(
            errors, "pueblo 3: tiene que tener una zona centro comunitario y el mapa tiene 0"));
}

TEST_F(MapTest, CommunityCenterWithoutEntranceFromTownIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_TOWN].remove_entity_at(EntityKind::PORTAL, 3, 0);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors,
                                     "pueblo 3: ningun portal lleva a la zona centro comunitario"));
}

TEST_F(MapTest, CommunityCenterPortalToFarmIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_COMMUNITY_CENTER].add_entity(
            EntitySpawn{EntityKind::PORTAL, 3.5f, 3.5f, ZONE_FARM, 1.5f, 1.5f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(
            has_error_containing(errors, "lleva a granja 0 pero esas zonas no se pueden conectar"));
}

TEST_F(MapTest, MissingBundleIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_COMMUNITY_CENTER].remove_entity_at(EntityKind::BUNDLE, 1, 0);  // metals

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "centro comunitario 4: falta el set metals"));
}

TEST_F(MapTest, RepeatedBundleIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_COMMUNITY_CENTER].add_entity(
            EntitySpawn{EntityKind::BUNDLE, 2.5f, 1.5f, 0, 0.0f, 0.0f, BUNDLE_CROPS_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "centro comunitario 4: tiene 2 sets crops"));
}

TEST_F(MapTest, UnknownBundleIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_COMMUNITY_CENTER].add_entity(
            EntitySpawn{EntityKind::BUNDLE, 2.5f, 1.5f, 0, 0.0f, 0.0f, "fishing", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "el set 'fishing' no existe"));
}

TEST_F(MapTest, BundleOutsideCommunityCenterIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_TOWN].add_entity(
            EntitySpawn{EntityKind::BUNDLE, 3.5f, 3.5f, 0, 0.0f, 0.0f, BUNDLE_MONEY_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(
            has_error_containing(errors, "pueblo 3: los sets solo van en el centro comunitario"));
}

TEST_F(MapTest, MissingBarnIsInvalid) {
    Map map = make_minimal_valid_map();
    erase_zone(map, ZONE_BARN);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(
            errors, "granja 0: tiene que tener una zona granero y el mapa tiene 0"));
}

TEST_F(MapTest, TwoBarnsAreInvalid) {
    Map map = make_minimal_valid_map();
    Zone second_barn(16, ZoneType::BARN, 0, 4, 4);
    second_barn.add_entity(EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, 0, 0.5f, 3.5f, "", ""});
    map.add_zone(second_barn);
    map.zones()[ZONE_FARM].add_entity(
            EntitySpawn{EntityKind::PORTAL, 0.5f, 1.5f, 16, 1.5f, 1.5f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "tiene que tener una zona granero y el mapa tiene 2"));
}

TEST_F(MapTest, BarnPortalToTownIsInvalid) {
    Map map = make_minimal_valid_map();
    map.find_zone(ZONE_BARN)->add_entity(
            EntitySpawn{EntityKind::PORTAL, 1.5f, 1.5f, ZONE_TOWN, 1.5f, 2.5f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(
            has_error_containing(errors, "lleva a pueblo 3 pero esas zonas no se pueden conectar"));
}

TEST_F(MapTest, TownPortalToBarnIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_TOWN].add_entity(
            EntitySpawn{EntityKind::PORTAL, 0.5f, 0.5f, ZONE_BARN, 1.5f, 1.5f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors,
                                     "lleva a granero 2 pero esas zonas no se pueden conectar"));
}

TEST_F(MapTest, BarnWithoutEntranceFromFarmIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_FARM].remove_entity_at(EntityKind::PORTAL, 0, 0);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "granja 0: ningun portal lleva a la zona granero"));
}

TEST_F(MapTest, BarnZoneTypeSurvivesWritingAndReadingBack) {
    const std::filesystem::path path =
            std::filesystem::temp_directory_path() / "stardew_test_barn.toml";
    writer.write(make_minimal_valid_map(), path.string());
    const Map reloaded = parser.load(path.string());

    const Zone* barn = reloaded.find_zone(ZONE_BARN);
    ASSERT_NE(barn, nullptr);
    EXPECT_EQ(barn->type(), ZoneType::BARN);
    EXPECT_TRUE(validator.validate(reloaded).empty());
}

TEST_F(MapTest, PortalToUnknownZoneIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_FARM].add_entity(
            EntitySpawn{EntityKind::PORTAL, 1.0f, 1.0f, 999, 1.0f, 1.0f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "zona inexistente 999"));
}

// Un portal cuyo destino cae fuera de la grilla de la zona destino es invalido.
TEST_F(MapTest, PortalToOutOfBoundsTargetIsInvalid) {
    Map map = make_minimal_valid_map();
    // El pueblo (id 1) es 4x4: la coordenada (10, 10) no cae dentro.
    map.zones()[ZONE_FARM].add_entity(
            EntitySpawn{EntityKind::PORTAL, 1.0f, 1.0f, ZONE_TOWN, 10.0f, 10.0f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "no caminable"));
}

// Un portal cuyo destino cae sobre un tile solido (pared) es invalido.
TEST_F(MapTest, PortalToSolidTargetIsInvalid) {
    Map map = make_minimal_valid_map();
    // El pueblo (id 1) es 4x4: marco el tile (3, 3) como pared (la (2, 2) tiene un portal).
    const uint16_t wall = map.add_tile(Tile{"wall", TileLayer::FOREGROUND, true, "", "##"});
    map.zones()[ZONE_TOWN].set_tile(3, 3, TileLayer::FOREGROUND, wall);
    map.zones()[ZONE_FARM].add_entity(
            EntitySpawn{EntityKind::PORTAL, 1.0f, 1.0f, ZONE_TOWN, 3.0f, 3.0f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "no caminable"));
}

// Un portal hace transitable su celda aunque esté sobre un objeto sólido (ej. una puerta).
TEST_F(MapTest, PortalMakesSolidCellWalkable) {
    Map map = make_minimal_valid_map();
    Tile house{"house", TileLayer::FOREGROUND, true, "", "HH"};
    house.footprint_w = 2;
    house.footprint_h = 2;
    const uint16_t index = map.add_tile(house);
    Zone& town = map.zones()[ZONE_TOWN];
    town.set_tile(0, 2, TileLayer::FOREGROUND, index);  // huella (0..1, 2..3)
    ASSERT_TRUE(town.is_solid_at(0, 3));

    town.add_entity(EntitySpawn{EntityKind::PORTAL, 0.5f, 3.5f, 0, 1.5f, 2.5f, "", ""});

    EXPECT_FALSE(town.is_solid_at(0, 3));
    EXPECT_TRUE(town.is_solid_at(1, 3));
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
    map.zones()[ZONE_TOWN] = Zone(0, ZoneType::TOWN, 0, 4, 4);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "repiten el id 0"));
}

TEST_F(MapTest, NpcWithoutNameIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_TOWN].add_entity(
            EntitySpawn{EntityKind::NPC, 1.0f, 1.0f, 0, 0.0f, 0.0f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "no tiene nombre"));
}

// La cama no puede quedar encerrada en un arbol: el jugador no podria
// levantarse.
TEST_F(MapTest, BedOnSolidTileIsInvalid) {
    Map map = make_minimal_valid_map();
    const uint16_t tree = map.add_tile(Tile{"tree", TileLayer::FOREGROUND, true, "", "TT"});
    map.find_zone(ZONE_HOUSE)
            ->set_tile(1, 1, TileLayer::FOREGROUND, tree);  // la cama está en la casa

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "tile solido"));
}

// Un NPC dentro de un arbol tampoco es un mapa valido.
TEST_F(MapTest, NpcInsideWallIsInvalid) {
    Map map = make_minimal_valid_map();
    const uint16_t wall = map.add_tile(Tile{"wall", TileLayer::FOREGROUND, true, "", "##"});
    map.zones()[ZONE_TOWN].set_tile(1, 1, TileLayer::FOREGROUND, wall);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "tile solido"));
}

// Una entidad fuera de la grilla de la zona tampoco es valida.
TEST_F(MapTest, EntityOutsideZoneIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_FARM].add_entity(
            EntitySpawn{EntityKind::BED, 40.0f, 40.0f, 0, 0.0f, 0.0f, "", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "fuera de la zona"));
}

// Escribir un mapa y volver a leerlo tiene que dar el mismo mapa: es lo que
// permite al editor guardar sin duplicar la sintaxis del formato.
TEST_F(MapTest, WritingAndReadingBackKeepsTheMap) {
    const Map original = parser.load(default_map_path());

    const std::filesystem::path path =
            std::filesystem::temp_directory_path() / "stardew_test_roundtrip.toml";
    writer.write(original, path.string());

    const Map reloaded = parser.load(path.string());

    EXPECT_EQ(reloaded.name(), original.name());
    ASSERT_EQ(reloaded.palette().size(), original.palette().size());
    for (std::size_t i = 0; i < original.palette().size(); ++i) {
        EXPECT_EQ(reloaded.palette()[i].id, original.palette()[i].id);
        EXPECT_EQ(reloaded.palette()[i].layer, original.palette()[i].layer);
        EXPECT_EQ(reloaded.palette()[i].is_solid, original.palette()[i].is_solid);
        EXPECT_EQ(reloaded.palette()[i].asset_path, original.palette()[i].asset_path);
        EXPECT_EQ(reloaded.palette()[i].glyph, original.palette()[i].glyph);
    }

    ASSERT_EQ(reloaded.zones().size(), original.zones().size());
    for (std::size_t i = 0; i < original.zones().size(); ++i) {
        const Zone& before = original.zones()[i];
        const Zone* after = reloaded.find_zone(before.id());
        ASSERT_NE(after, nullptr);
        EXPECT_EQ(after->type(), before.type());
        EXPECT_EQ(after->dungeon_level(), before.dungeon_level());
        EXPECT_EQ(after->width(), before.width());
        EXPECT_EQ(after->height(), before.height());

        for (uint16_t row = 0; row < before.height(); ++row) {
            for (uint16_t column = 0; column < before.width(); ++column) {
                EXPECT_EQ(after->tile_index_at(column, row, TileLayer::BACKGROUND),
                          before.tile_index_at(column, row, TileLayer::BACKGROUND))
                        << "fondo " << column << "," << row;
                EXPECT_EQ(after->tile_index_at(column, row, TileLayer::FOREGROUND),
                          before.tile_index_at(column, row, TileLayer::FOREGROUND))
                        << "objeto " << column << "," << row;
            }
        }

        ASSERT_EQ(after->entities().size(), before.entities().size());
        for (std::size_t j = 0; j < before.entities().size(); ++j) {
            EXPECT_EQ(after->entities()[j].kind, before.entities()[j].kind);
            EXPECT_FLOAT_EQ(after->entities()[j].x, before.entities()[j].x);
            EXPECT_FLOAT_EQ(after->entities()[j].y, before.entities()[j].y);
            EXPECT_EQ(after->entities()[j].target_zone, before.entities()[j].target_zone);
            EXPECT_FLOAT_EQ(after->entities()[j].target_x, before.entities()[j].target_x);
            EXPECT_FLOAT_EQ(after->entities()[j].target_y, before.entities()[j].target_y);
            EXPECT_EQ(after->entities()[j].label, before.entities()[j].label);
            EXPECT_EQ(after->entities()[j].asset_path, before.entities()[j].asset_path);
        }
    }
}

// Un mapa armado a mano (sin archivos) tambien se puede guardar y releer.
// La paleta no puede superar el limite (uint16_t).
TEST_F(MapTest, PaletteOverLimitThrows) {
    std::string contents = "name = \"x\"\n";
    contents += "palette = []\n";
    for (std::size_t i = 0; i < MAX_PALETTE_SIZE + 1; ++i) {
        contents += "[[palette]]\n";
        // Usamos glifos distintos para no caer en la validacion de duplicados.
        contents +=
                "char = '" + std::string(GLYPH_WIDTH, GLYPH_POOL[i % GLYPH_POOL.size()]) + "'\n";
        contents += "id = \"tile_" + std::to_string(i) + "\"\n";
    }
    contents += "[[zones]]\n";
    contents += "id = 0\n";
    contents += "type = \"farm\"\n";
    contents += "width = 1\n";
    contents += "height = 1\n";
    contents += "ground = [\"" + std::string(GLYPH_WIDTH, GLYPH_POOL[0]) + "\"]\n";
    const std::filesystem::path path = write_temp_map(contents);
    EXPECT_THROW(parser.load(path.string()), MapParseError);
}

// Reemplazar una zona por una construida a mano pierde su paleta, pero el
// mapa vuelve a sincronizarla cuando agrega tiles o cambia la paleta.
TEST_F(MapTest, ReplacingZoneReSyncedByMapPalette) {
    Map map = make_minimal_valid_map();
    Zone bad(ZONE_TOWN, ZoneType::TOWN, 0, 4, 4);
    bad.add_entity(EntitySpawn{EntityKind::NPC, 1.0f, 1.0f, 0, 0.0f, 0.0f, "pierre", ""});
    bad.add_entity(EntitySpawn{EntityKind::PORTAL, 2.5f, 2.5f, 0, 3.5f, 3.5f, "", ""});
    map.zones()[ZONE_TOWN] = bad;

    map.add_tile(Tile{"wall", TileLayer::FOREGROUND, true, "", "##"});

    EXPECT_EQ(map.zones()[ZONE_TOWN].tile_index_of("grass"), map.tile_index_of("grass"));
    EXPECT_FALSE(map.zones()[ZONE_TOWN].is_solid_at(0, 0));
}

// Una decoración de varias celdas cubre toda su huella y se borra entera desde cualquiera de ellas.
TEST_F(MapTest, DecorationFootprintCoversAllItsCells) {
    Map map = make_minimal_valid_map();
    Tile rug{"rug", TileLayer::DECORATION, false, "", "rr"};
    rug.footprint_w = 3;
    rug.footprint_h = 2;
    const uint16_t index = map.add_tile(rug);
    Zone& barn = map.zones()[ZONE_BARN];
    barn.set_tile(0, 0, TileLayer::DECORATION, index);  // huella (0..2, 0..1)

    for (uint16_t y = 0; y < 2; ++y) {
        for (uint16_t x = 0; x < 3; ++x) {
            uint16_t anchor_x = 9;
            uint16_t anchor_y = 9;
            ASSERT_TRUE(barn.object_covers(x, y, anchor_x, anchor_y, TileLayer::DECORATION));
            EXPECT_EQ(anchor_x, 0);
            EXPECT_EQ(anchor_y, 0);
        }
    }
    EXPECT_FALSE(barn.is_solid_at(1, 1));

    barn.clear_tile(2, 1, TileLayer::DECORATION);

    EXPECT_FALSE(barn.has_tile_at(0, 0, TileLayer::DECORATION));
    uint16_t anchor_x = 0;
    uint16_t anchor_y = 0;
    EXPECT_FALSE(barn.object_covers(1, 0, anchor_x, anchor_y, TileLayer::DECORATION));
}

// Una celda con pared es sólida, y deja de serlo al quitarla.
TEST_F(MapTest, WallMakesItsCellSolid) {
    Map map = make_minimal_valid_map();
    const uint16_t wall = map.add_tile(Tile{"brick", TileLayer::WALL, true, "", "bb"});
    Zone& barn = map.zones()[ZONE_BARN];

    barn.set_tile(0, 0, TileLayer::WALL, wall);

    EXPECT_TRUE(barn.is_solid_at(0, 0));
    EXPECT_FALSE(barn.is_solid_at(1, 0));

    barn.clear_tile(0, 0, TileLayer::WALL);

    EXPECT_FALSE(barn.has_tile_at(0, 0, TileLayer::WALL));
    EXPECT_FALSE(barn.is_solid_at(0, 0));
}

// Paredes y decoraciones se guardan y se vuelven a leer igual, con la huella de la decoración.
TEST_F(MapTest, WallsAndDecorationsSurviveWritingAndReadingBack) {
    Map map = make_minimal_valid_map();
    const uint16_t wall = map.add_tile(Tile{"brick", TileLayer::WALL, true, "", "bb"});
    Tile rug{"rug", TileLayer::DECORATION, false, "", "rr"};
    rug.footprint_w = 2;
    const uint16_t decoration = map.add_tile(rug);
    Zone& barn = map.zones()[ZONE_BARN];
    barn.set_tile(3, 3, TileLayer::WALL, wall);
    barn.set_tile(0, 1, TileLayer::DECORATION, decoration);  // huella (0..1, 1)

    const std::filesystem::path path =
            std::filesystem::temp_directory_path() / "stardew_test_walls_decorations.toml";
    writer.write(map, path.string());
    const Map reloaded = parser.load(path.string());
    const Zone& after = *reloaded.find_zone(ZONE_BARN);

    ASSERT_TRUE(after.has_tile_at(3, 3, TileLayer::WALL));
    EXPECT_EQ(after.tile_at(3, 3, TileLayer::WALL).id, "brick");
    EXPECT_TRUE(after.is_solid_at(3, 3));

    ASSERT_TRUE(after.has_tile_at(0, 1, TileLayer::DECORATION));
    EXPECT_EQ(after.tile_at(0, 1, TileLayer::DECORATION).id, "rug");
    uint16_t anchor_x = 9;
    uint16_t anchor_y = 9;
    ASSERT_TRUE(after.object_covers(1, 1, anchor_x, anchor_y, TileLayer::DECORATION));
    EXPECT_EQ(anchor_x, 0);
    EXPECT_EQ(anchor_y, 1);
    EXPECT_FALSE(after.has_tile_at(0, 0, TileLayer::WALL));
}

TEST_F(MapTest, NonSolidWallIsInvalid) {
    Map map = make_minimal_valid_map();
    const uint16_t wall = map.add_tile(Tile{"glass", TileLayer::WALL, false, "", "gg"});
    map.zones()[ZONE_BARN].set_tile(0, 0, TileLayer::WALL, wall);

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "tiene que ser sólido"));
}

// Una decoración y un objeto pueden compartir celdas: están en capas distintas y no se pisan.
TEST_F(MapTest, DecorationAndObjectInTheSameCellDoNotOverlap) {
    Map map = make_minimal_valid_map();
    Tile rug{"rug", TileLayer::DECORATION, false, "", "rr"};
    rug.footprint_w = 2;
    const uint16_t decoration = map.add_tile(rug);
    const uint16_t table = map.add_tile(Tile{"table", TileLayer::FOREGROUND, true, "", "tt"});
    Zone& barn = map.zones()[ZONE_BARN];

    barn.set_tile(0, 0, TileLayer::DECORATION, decoration);  // huella (0..1, 0)
    barn.set_tile(1, 0, TileLayer::FOREGROUND, table);

    EXPECT_TRUE(barn.has_tile_at(0, 0, TileLayer::DECORATION));
    EXPECT_TRUE(barn.has_tile_at(1, 0, TileLayer::FOREGROUND));

    uint16_t anchor_x = 9;
    uint16_t anchor_y = 9;
    ASSERT_TRUE(barn.object_covers(1, 0, anchor_x, anchor_y, TileLayer::DECORATION));
    EXPECT_EQ(anchor_x, 0);
    ASSERT_TRUE(barn.object_covers(1, 0, anchor_x, anchor_y, TileLayer::FOREGROUND));
    EXPECT_EQ(anchor_x, 1);

    // Borrar el objeto no toca la decoración
    barn.clear_tile(1, 0, TileLayer::FOREGROUND);
    EXPECT_TRUE(barn.has_tile_at(0, 0, TileLayer::DECORATION));
    EXPECT_FALSE(barn.has_tile_at(1, 0, TileLayer::FOREGROUND));
}

TEST_F(MapTest, DungeonLevelWithTooFewEnemySpawnsIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[level_id(1)].remove_entity_at(EntityKind::SPAWN_POINT, 0, 0);  // quedan 3

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "mazmorra nivel 1: tiene 3 spawns de enemigos"));
}

TEST_F(MapTest, EnemySpawnInDungeonEntranceIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_DUNGEON_ENTRANCE].add_entity(
            EntitySpawn{EntityKind::SPAWN_POINT, 0.5f, 0.5f, 0, 0.0f, 0.0f, ENEMY_SPAWN_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "los spawns de enemigos solo van en los niveles"));
}

TEST_F(MapTest, EnemySpawnInTownIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_TOWN].add_entity(
            EntitySpawn{EntityKind::SPAWN_POINT, 3.5f, 3.5f, 0, 0.0f, 0.0f, ENEMY_SPAWN_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "pueblo 3: los spawns de enemigos solo van"));
}

TEST_F(MapTest, EnemySpawnOnSolidCellIsInvalid) {
    Map map = make_minimal_valid_map();
    const uint16_t wall = map.add_tile(Tile{"brick", TileLayer::WALL, true, "", "bb"});
    map.zones()[level_id(1)].set_tile(3, 0, TileLayer::WALL, wall);  // celda de un spawn

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "spawn de enemigos en (3, 0) está sobre una celda"));
}

TEST_F(MapTest, SpikesOnSolidCellIsInvalid) {
    Map map = make_minimal_valid_map();
    const uint16_t rock = map.add_tile(Tile{"rock", TileLayer::FOREGROUND, true, "", "rk"});
    map.zones()[level_id(1)].set_tile(0, 2, TileLayer::FOREGROUND, rock);  // celda de pinches

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "los pinches en (0, 2) están sobre una celda sólida"));
}

TEST_F(MapTest, FlamethrowerWithoutWallIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[level_id(1)].clear_tile(0, 5, TileLayer::WALL);  // pared de un lanzallamas

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "el lanzallamas en (0, 5) no está sobre una pared"));
}

TEST_F(MapTest, TrapInTownIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[ZONE_TOWN].add_entity(
            EntitySpawn{EntityKind::TRAP, 3.5f, 3.5f, 0, 0.0f, 0.0f, TRAP_SPIKES_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "pueblo 3: las trampas solo van en los niveles"));
}

TEST_F(MapTest, DungeonLevelWithTooFewTrapsIsInvalid) {
    Map map = make_minimal_valid_map();
    Zone& level1 = map.zones()[level_id(1)];
    level1.remove_entity_at(EntityKind::TRAP, 0, 2);  // queda 1 pinche
    level1.remove_entity_at(EntityKind::TRAP, 0, 5);  // queda 1 lanzallamas

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "mazmorra nivel 1: tiene 1 trampas 'spikes'"));
    EXPECT_TRUE(has_error_containing(errors, "mazmorra nivel 1: tiene 1 trampas 'flamethrower'"));
}

TEST_F(MapTest, UnknownTrapLabelIsInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[level_id(1)].add_entity(
            EntitySpawn{EntityKind::TRAP, 3.5f, 2.5f, 0, 0.0f, 0.0f, "arrows", ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "la trampa 'arrows' en (3, 2) no es un tipo"));
}

// Sin una celda transitable del lado al que dispara, el lanzallamas no tiene hacia dónde disparar
TEST_F(MapTest, FlamethrowerWithNowhereToShootIsInvalid) {
    Map map = make_minimal_valid_map();
    const uint16_t wall = map.add_tile(Tile{"dungeon_wall", TileLayer::WALL, true, "", "DW"});
    map.zones()[level_id(1)].set_tile(0, 4, TileLayer::WALL, wall);  // donde pega el de (0, 5)

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "el lanzallamas en (0, 5) no tiene hacia dónde"));
}

// La celda de llegada de un portal ((1, 2) en cada nivel) no puede recibir el fuego
TEST_F(MapTest, FlamethrowerShootingAPortalArrivalIsInvalid) {
    Map map = make_minimal_valid_map();
    const uint16_t wall = map.add_tile(Tile{"dungeon_wall", TileLayer::WALL, true, "", "DW"});
    Zone& level1 = map.zones()[level_id(1)];
    level1.set_tile(1, 3, TileLayer::WALL, wall);
    level1.add_entity(EntitySpawn{EntityKind::TRAP, 1.5f, 3.5f, 0, 0.0f, 0.0f,
                                  TRAP_FLAMETHROWER_UP_LABEL, ""});  // pega en (1, 2)

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "el lanzallamas en (1, 3) dispara sobre una celda"));
}

TEST_F(MapTest, SpikesOnAPortalArrivalAreInvalid) {
    Map map = make_minimal_valid_map();
    map.zones()[level_id(1)].add_entity(
            EntitySpawn{EntityKind::TRAP, 1.5f, 2.5f, 0, 0.0f, 0.0f, TRAP_SPIKES_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "los pinches en (1, 2) están sobre la llegada"));
}

TEST_F(MapTest, FlamethrowerWithoutDirectionIsInvalid) {
    Map map = make_minimal_valid_map();
    const uint16_t wall = map.add_tile(Tile{"dungeon_wall", TileLayer::WALL, true, "", "DW"});
    Zone& level1 = map.zones()[level_id(1)];
    level1.set_tile(2, 5, TileLayer::WALL, wall);
    level1.add_entity(
            EntitySpawn{EntityKind::TRAP, 2.5f, 5.5f, 0, 0.0f, 0.0f, TRAP_FLAMETHROWER_LABEL, ""});

    const std::vector<std::string> errors = validator.validate(map);
    EXPECT_TRUE(has_error_containing(errors, "el lanzallamas en (2, 5) no indica hacia dónde"));
}

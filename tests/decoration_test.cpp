#include "game/farm/decoration.h"

#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "game/farm/chest_system.h"
#include "game/farm/decoration_system.h"
#include "game/farm/farm.h"
#include "game/housing/bed_manager.h"
#include "game/player.h"
#include "game/player_registry.h"
#include "game/tools/tool_catalog.h"
#include "game/town/merchant/marnie.h"
#include "game/utils/position.h"
#include "game/utils/tile_pos.h"
#include "game/world.h"
#include "map/map.h"
#include "map/zone.h"
#include "persistence/save_serializer.h"

namespace {

Zone make_decorable_zone(uint16_t id, ZoneType type, uint16_t width = 8, uint16_t height = 8) {
    Zone zone(id, type, 0, width, height);
    std::vector<Tile> palette = {
            Tile{"floor", TileLayer::BACKGROUND, false, "", ".."},
            Tile{"wall", TileLayer::WALL, true, "", "WW"},
    };
    zone.set_palette(palette);
    for (uint16_t x = 0; x < width; ++x) {
        zone.set_tile(x, 0, TileLayer::WALL, 1);
    }
    return zone;
}

Player& add_player_with_item(PlayerRegistry& players, uint32_t id, uint16_t zone_id, TilePos pos,
                             ItemType item, uint32_t quantity = 1) {
    players.add(
            Player(id, "p" + std::to_string(id), PlayerAppearance{}, zone_id,
                   Position(static_cast<float>(pos.x) + 0.5f, static_cast<float>(pos.y) + 0.5f)));
    Player& player = *players.find(id);
    EXPECT_EQ(player.add_item(item, quantity), 0u);
    const auto slots = player.to_inventory().slots;
    for (uint8_t idx = 0; idx < slots.size(); ++idx) {
        if (slots[idx].type == item) {
            player.select_slot(idx);
            break;
        }
    }
    return player;
}

}  // namespace

TEST(DecorationTest, CatalogAndToolCatalogRegisterAll21Decorations) {
    EXPECT_EQ(all_decorations().size(), 21u);

    ToolCatalog tools;
    for (const DecorationData& deco: all_decorations()) {
        EXPECT_TRUE(is_decoration(deco.item));
        const auto spec = tools.find(deco.item);
        ASSERT_TRUE(spec.has_value());
        EXPECT_EQ(spec->kind, ToolKind::PLACE_DECORATION);
        EXPECT_TRUE(spec->changes_inventory);
    }
}

TEST(DecorationTest, PlacesFloorDecorationsInHouseFarmAndBarnOnly) {
    DecorationSystem system;
    Farm farm;

    const std::vector<ZoneType> allowed = {ZoneType::HOUSE, ZoneType::FARM, ZoneType::BARN};
    for (std::size_t i = 0; i < allowed.size(); ++i) {
        Zone zone = make_decorable_zone(static_cast<uint16_t>(10 + i), allowed[i]);
        PlayerRegistry players;
        Player& player =
                add_player_with_item(players, 1, zone.id(), TilePos(1, 1), ItemType::WOODEN_CHAIR);

        EXPECT_TRUE(
                system.place(farm, player, players, zone, TilePos(3, 3), ItemType::WOODEN_CHAIR));
        EXPECT_EQ(player.count_item(ItemType::WOODEN_CHAIR), 0u);
        EXPECT_TRUE(farm.has_decoration_at(zone.id(), TilePos(3, 3)));
    }

    Zone town = make_decorable_zone(99, ZoneType::TOWN);
    PlayerRegistry players;
    Player& player =
            add_player_with_item(players, 1, town.id(), TilePos(1, 1), ItemType::WOODEN_CHAIR);
    EXPECT_FALSE(system.place(farm, player, players, town, TilePos(3, 3), ItemType::WOODEN_CHAIR));
    EXPECT_EQ(player.count_item(ItemType::WOODEN_CHAIR), 1u);
}

TEST(DecorationTest, MultiTileFloorDecorationValidatesFullFootprintAndBodies) {
    DecorationSystem system;
    Farm farm;
    Zone house = make_decorable_zone(10, ZoneType::HOUSE, 6, 6);
    PlayerRegistry players;
    Player& player = add_player_with_item(players, 1, house.id(), TilePos(1, 1),
                                          ItemType::TALL_POTTED_PLANT, 2);

    // Planta grande es 1x2: en (3, 5) se sale del alto (6) -> rechazada atomicamente.
    EXPECT_FALSE(
            system.place(farm, player, players, house, TilePos(3, 5), ItemType::TALL_POTTED_PLANT));
    EXPECT_EQ(player.count_item(ItemType::TALL_POTTED_PLANT), 2u);

    // En (3, 2) ocupa (3, 2) y (3, 3) y agrega 2 cuerpos solidos.
    EXPECT_TRUE(
            system.place(farm, player, players, house, TilePos(3, 2), ItemType::TALL_POTTED_PLANT));
    EXPECT_EQ(player.count_item(ItemType::TALL_POTTED_PLANT), 1u);
    EXPECT_TRUE(farm.has_decoration_at(house.id(), TilePos(3, 2)));
    EXPECT_TRUE(farm.has_decoration_at(house.id(), TilePos(3, 3)));

    std::vector<const Body*> bodies;
    farm.collect_bodies(bodies);
    EXPECT_EQ(bodies.size(), 2u);

    // Solapar la segunda celda (3, 3) falla.
    EXPECT_FALSE(
            system.place(farm, player, players, house, TilePos(3, 3), ItemType::TALL_POTTED_PLANT));
}

TEST(DecorationTest, NonSolidRugDoesNotBlockMovementAndRejectsTilledSoil) {
    DecorationSystem system;
    Farm farm;
    Zone patio = make_decorable_zone(11, ZoneType::FARM, 8, 8);
    farm.till(TilePos(4, 4));

    PlayerRegistry players;
    Player& player =
            add_player_with_item(players, 1, patio.id(), TilePos(2, 2), ItemType::ROUND_RUG, 2);

    // Alfombra 2x2 en (3, 3) pisaria la tierra arada en (4, 4) -> rechazada.
    EXPECT_FALSE(system.place(farm, player, players, patio, TilePos(3, 3), ItemType::ROUND_RUG));

    // En (2, 2) (incluso debajo del jugador, porque no es solida) si se coloca y no agrega bodies.
    EXPECT_TRUE(system.place(farm, player, players, patio, TilePos(2, 2), ItemType::ROUND_RUG));
    EXPECT_TRUE(farm.has_decoration_at(patio.id(), TilePos(3, 3)));

    std::vector<const Body*> bodies;
    farm.collect_bodies(bodies);
    EXPECT_TRUE(bodies.empty());
}

TEST(DecorationTest, WallDecorationsRequireWallLayerRejectPortalsAndOutdoorFarm) {
    DecorationSystem system;
    Farm farm;
    Zone house = make_decorable_zone(12, ZoneType::HOUSE, 8, 8);
    house.add_entity(EntitySpawn{EntityKind::PORTAL, 5.5f, 0.5f, 1, 1.5f, 1.5f, "exit", ""});

    PlayerRegistry players;
    Player& player =
            add_player_with_item(players, 1, house.id(), TilePos(2, 2), ItemType::COW_PAINTING, 2);

    // Cuadro de vaca (2x1, WALL): en el piso (2, 2) falla.
    EXPECT_FALSE(system.place(farm, player, players, house, TilePos(2, 2), ItemType::COW_PAINTING));
    // Sobre una puerta en la pared (4, 0)-(5, 0) falla.
    EXPECT_FALSE(system.place(farm, player, players, house, TilePos(4, 0), ItemType::COW_PAINTING));
    // En pared libre (2, 0) ocupa (2, 0) y (3, 0) -> exito, sin cuerpos solidos extra.
    EXPECT_TRUE(system.place(farm, player, players, house, TilePos(2, 0), ItemType::COW_PAINTING));
    EXPECT_TRUE(farm.has_decoration_at(house.id(), TilePos(2, 0)));
    EXPECT_TRUE(farm.has_decoration_at(house.id(), TilePos(3, 0)));

    std::vector<const Body*> bodies;
    farm.collect_bodies(bodies);
    EXPECT_TRUE(bodies.empty());

    // Item de piso (silla) no puede ir en la pared (6, 0).
    Player& p2 =
            add_player_with_item(players, 2, house.id(), TilePos(6, 2), ItemType::WOODEN_CHAIR);
    EXPECT_FALSE(system.place(farm, p2, players, house, TilePos(6, 0), ItemType::WOODEN_CHAIR));

    // Los cuadros no se cuelgan en la granja (exterior).
    Zone patio = make_decorable_zone(13, ZoneType::FARM, 8, 8);
    Player& p3 = add_player_with_item(players, 3, patio.id(), TilePos(2, 2), ItemType::WALL_CLOCK);
    EXPECT_FALSE(system.place(farm, p3, players, patio, TilePos(2, 0), ItemType::WALL_CLOCK));
}

TEST(DecorationTest, SnapshotIdsStayStableWhenChestsAreAdded) {
    DecorationSystem deco_system;
    ChestSystem chest_system;
    Farm farm;
    Zone house = make_decorable_zone(15, ZoneType::HOUSE, 8, 8);
    PlayerRegistry players;
    Player& p1 = add_player_with_item(players, 1, house.id(), TilePos(1, 1), ItemType::WALL_CLOCK);
    ASSERT_TRUE(deco_system.place(farm, p1, players, house, TilePos(4, 0), ItemType::WALL_CLOCK));

    WorldSnapshot before;
    farm.fill_snapshot(before, 0);
    ASSERT_EQ(before.objects.size(), 1u);
    const uint32_t clock_id = before.objects[0].object_id;
    EXPECT_EQ(before.objects[0].type, ObjectType::FURNITURE);
    EXPECT_EQ(before.objects[0].item_type, ItemType::WALL_CLOCK);

    // Agregar un cofre despues no cambia el object_id del reloj.
    Player& p2 = add_player_with_item(players, 2, house.id(), TilePos(1, 2), ItemType::CHEST);
    ASSERT_TRUE(chest_system.place(farm, p2, players, house, TilePos(3, 4), 0));

    WorldSnapshot after;
    farm.fill_snapshot(after, 0);
    ASSERT_EQ(after.objects.size(), 2u);
    bool found_clock = false;
    uint32_t chest_id = 0;
    for (const WorldObjectSnapshot& obj: after.objects) {
        if (obj.type == ObjectType::FURNITURE && obj.item_type == ItemType::WALL_CLOCK) {
            EXPECT_EQ(obj.object_id, clock_id);
            found_clock = true;
        } else if (obj.type == ObjectType::CHEST) {
            chest_id = obj.object_id;
        }
    }
    EXPECT_TRUE(found_clock);
    EXPECT_NE(chest_id, 0u);
    EXPECT_NE(chest_id, clock_id);
}

TEST(DecorationTest, ProtectedCellsBlockSolidDecorationsAndChests) {
    Map map("test");
    map.add_tile(Tile{"floor", TileLayer::BACKGROUND, false, "", ".."});
    map.add_tile(Tile{"wall", TileLayer::WALL, true, "", "WW"});

    Zone farm_zone(1, ZoneType::FARM, 0, 8, 8);
    farm_zone.add_entity(EntitySpawn{EntityKind::PORTAL, 1.5f, 1.5f, 2, 2.5f, 5.5f, "house", ""});
    map.add_zone(farm_zone);

    Zone house(2, ZoneType::HOUSE, 0, 8, 8);
    house.add_entity(EntitySpawn{EntityKind::PORTAL, 1.5f, 7.5f, 1, 2.5f, 2.5f, "exit", ""});
    house.add_entity(EntitySpawn{EntityKind::BED, 6.5f, 2.5f, 0, 0.0f, 0.0f, "bed", ""});
    map.add_zone(house);

    const Zone& house_ref = *map.find_zone(2);
    BedManager bed_manager;
    bed_manager.initialize(&house_ref);

    Farm farm;
    farm.configure_house_zone(house_ref);
    farm.configure_protected_tiles(map, bed_manager);

    DecorationSystem deco_system;
    ChestSystem chest_system;
    PlayerRegistry players;
    Player& p1 = add_player_with_item(players, 1, house_ref.id(), TilePos(4, 6),
                                      ItemType::SMALL_BARREL, 5);
    Player& p2 =
            add_player_with_item(players, 2, house_ref.id(), TilePos(4, 6), ItemType::CHEST, 5);

    // Llegada del portal de la granja (2, 5): ni mueble ni cofre.
    EXPECT_FALSE(
            deco_system.place(farm, p1, players, house_ref, TilePos(2, 5), ItemType::SMALL_BARREL));
    EXPECT_FALSE(chest_system.place(farm, p2, players, house_ref, TilePos(2, 5), 0));

    // Pegado a la puerta (1, 6): ni mueble ni cofre.
    EXPECT_FALSE(
            deco_system.place(farm, p1, players, house_ref, TilePos(1, 6), ItemType::SMALL_BARREL));
    EXPECT_FALSE(chest_system.place(farm, p2, players, house_ref, TilePos(1, 6), 0));

    // Pegado a la cama (6, 3) y celda fija de despertar (5, 3): bloqueadas.
    EXPECT_FALSE(
            deco_system.place(farm, p1, players, house_ref, TilePos(6, 3), ItemType::SMALL_BARREL));
    EXPECT_FALSE(
            deco_system.place(farm, p1, players, house_ref, TilePos(5, 3), ItemType::SMALL_BARREL));

    // Celda libre lejos de puertas/camas/llegada: si deja.
    EXPECT_TRUE(
            deco_system.place(farm, p1, players, house_ref, TilePos(2, 2), ItemType::SMALL_BARREL));
}

TEST(DecorationTest, AnimalsSkipSolidDecorationsAndMarnieDoesNotChargeWhenBarnFull) {
    Zone barn = make_decorable_zone(20, ZoneType::BARN, 4, 4);
    // Solo dejamos 2 celdas libres caminables en el granero: (1, 2) y (2, 2).
    for (uint16_t y = 1; y < 4; ++y) {
        for (uint16_t x = 0; x < 4; ++x) {
            if (!((x == 1 || x == 2) && y == 2)) {
                barn.set_tile(x, y, TileLayer::WALL, 1);
            }
        }
    }

    Farm farm;
    farm.configure_barn_zone(barn);

    DecorationSystem system;
    PlayerRegistry players;
    Player& player =
            add_player_with_item(players, 1, barn.id(), TilePos(0, 0), ItemType::SMALL_BARREL, 2);
    player.add_gold(500);

    // Ocupamos (1, 2) con un barril -> la vaca debe spawnear en (2, 2).
    ASSERT_TRUE(system.place(farm, player, players, barn, TilePos(1, 2), ItemType::SMALL_BARREL));
    EXPECT_TRUE(farm.add_animal(AnimalType::COW));
    ASSERT_EQ(farm.get_animals().size(), 1u);
    EXPECT_EQ(farm.get_animals()[0].get_position(), TilePos(2, 2));

    // Ya no quedan celdas libres en el granero -> Marnie rechaza y no cobra oro.
    Marnie marnie(farm);
    const uint32_t gold_before = player.get_gold();
    EXPECT_EQ(marnie.handle_buy(player, "vaca 1"),
              "No tenes espacio en la granja para esa cantidad de animales.");
    EXPECT_EQ(player.get_gold(), gold_before);
    EXPECT_EQ(farm.get_animals().size(), 1u);
}

TEST(DecorationTest, PickupMultiTileDecorationByNonAnchorCellReturnsItem) {
    DecorationSystem system;
    Farm farm;
    Zone house = make_decorable_zone(16, ZoneType::HOUSE, 8, 8);
    PlayerRegistry players;
    Player& player = add_player_with_item(players, 1, house.id(), TilePos(1, 1),
                                          ItemType::TALL_POTTED_PLANT);

    ASSERT_TRUE(
            system.place(farm, player, players, house, TilePos(3, 2), ItemType::TALL_POTTED_PLANT));
    ASSERT_EQ(player.count_item(ItemType::TALL_POTTED_PLANT), 0u);

    // Click en la celda inferior (3, 3), que no es el ancla (3, 2).
    EXPECT_TRUE(system.pickup(farm, player, house, TilePos(3, 3)));
    EXPECT_FALSE(farm.has_decoration_at(house.id(), TilePos(3, 2)));
    EXPECT_FALSE(farm.has_decoration_at(house.id(), TilePos(3, 3)));
    EXPECT_EQ(player.count_item_exact(ItemType::TALL_POTTED_PLANT, Quality::BASE), 1u);

    std::vector<const Body*> bodies;
    farm.collect_bodies(bodies);
    EXPECT_TRUE(bodies.empty());
}

TEST(DecorationTest, SaveSerializerAndRestoreValidateProtectedCells) {
    Map map("test");
    map.add_tile(Tile{"floor", TileLayer::BACKGROUND, false, "", ".."});
    map.add_tile(Tile{"wall", TileLayer::WALL, true, "", "WW"});

    Zone house(15, ZoneType::HOUSE, 0, 8, 8);
    for (uint16_t x = 0; x < 8; ++x) {
        house.set_tile(x, 0, TileLayer::WALL, 1);
    }
    house.add_entity(EntitySpawn{EntityKind::BED, 6.5f, 2.5f, 0, 0.0f, 0.0f, "bed", ""});
    map.add_zone(house);

    const Zone& house_ref = *map.find_zone(15);
    BedManager bed_manager;
    bed_manager.initialize(&house_ref);

    DecorationSystem system;
    Farm farm;
    farm.configure_house_zone(house_ref);
    farm.configure_protected_tiles(map, bed_manager);

    PlayerRegistry players;
    Player& player =
            add_player_with_item(players, 1, house_ref.id(), TilePos(1, 1), ItemType::WALL_CLOCK);
    ASSERT_TRUE(
            system.place(farm, player, players, house_ref, TilePos(4, 0), ItemType::WALL_CLOCK));

    GameSave save;
    save.version = 1;
    save.decorations = farm.decorations_to_save();
    // Silla sobre wake_position de cama virtual 2 (4, 3) y cofre sobre wake_position
    // de cama virtual 3 (3, 3), distinta de la celda fija (5, 3).
    save.decorations.push_back(DecorationSave{15, 4, 3, ItemType::WOODEN_CHAIR});
    save.chests.push_back(ChestSave{15, 3, 3, {}});
    save.chests.push_back(ChestSave{15, 2, 5, {}});

    SaveSerializer serializer;
    const GameSave restored = serializer.deserialize(serializer.serialize(save));
    ASSERT_EQ(restored.decorations.size(), 2u);

    GameEventLog event_log;
    World restored_world(map, event_log);
    restored_world.restore_chests(restored.chests);
    restored_world.restore_decorations(restored.decorations);

    // El reloj en pared valida se restaura; la silla en (4, 3) protegida se descarta.
    EXPECT_TRUE(restored_world.get_farm().has_decoration_at(15, TilePos(4, 0)));
    EXPECT_FALSE(restored_world.get_farm().has_decoration_at(15, TilePos(4, 3)));
    // El cofre en (3, 3) protegido se descarta; el cofre en (2, 5) libre se restaura.
    EXPECT_EQ(restored_world.get_farm().chest_at(15, TilePos(3, 3)), nullptr);
    EXPECT_NE(restored_world.get_farm().chest_at(15, TilePos(2, 5)), nullptr);
}

TEST(DecorationTest, VirtualBedSlotsAndWakePositionsAreProtected) {
    Map map("test");
    map.add_tile(Tile{"floor", TileLayer::BACKGROUND, false, "", ".."});

    // Una sola cama en (6, 2) -> BedManager arma 4 camas virtuales en x = 6, 5, 4, 3
    // con wake_position en (6, 3), (5, 3), (4, 3) y (3, 3).
    Zone house(2, ZoneType::HOUSE, 0, 10, 8);
    house.add_entity(EntitySpawn{EntityKind::BED, 6.5f, 2.5f, 0, 0.0f, 0.0f, "bed", ""});
    map.add_zone(house);

    const Zone* house_ptr = map.find_zone(2);
    ASSERT_NE(house_ptr, nullptr);

    BedManager bed_manager;
    bed_manager.initialize(house_ptr);

    Farm farm;
    farm.configure_house_zone(*house_ptr);
    farm.configure_protected_tiles(map, bed_manager);

    DecorationSystem deco_system;
    ChestSystem chest_system;
    PlayerRegistry players;
    Player& p1 = add_player_with_item(players, 1, house_ptr->id(), TilePos(1, 6),
                                      ItemType::WOODEN_CHAIR, 10);
    Player& p2 =
            add_player_with_item(players, 2, house_ptr->id(), TilePos(1, 6), ItemType::CHEST, 10);

    for (uint16_t slot = 0; slot < bed_manager.total_beds(); ++slot) {
        const Position wake = bed_manager.get_wake_position(slot);
        const TilePos wake_tile(tile_coord(wake.x), tile_coord(wake.y));
        const TilePos bed_tile = bed_manager.get_bed_tile(slot);

        EXPECT_FALSE(deco_system.place(farm, p1, players, *house_ptr, wake_tile,
                                       ItemType::WOODEN_CHAIR));
        EXPECT_FALSE(chest_system.place(farm, p2, players, *house_ptr, wake_tile, 0));
        EXPECT_FALSE(
                deco_system.place(farm, p1, players, *house_ptr, bed_tile, ItemType::WOODEN_CHAIR));
        EXPECT_FALSE(chest_system.place(farm, p2, players, *house_ptr, bed_tile, 0));
    }

    // Celda libre fuera de las camas virtuales y sus wake_position si se permite.
    EXPECT_TRUE(deco_system.place(farm, p1, players, *house_ptr, TilePos(8, 5),
                                  ItemType::WOODEN_CHAIR));
}

TEST(DecorationTest, FurnitureAndChestsCanSitOnRugAndRugCannotBePulledFromUnderneath) {
    DecorationSystem deco_system;
    ChestSystem chest_system;
    Farm farm;
    Zone house = make_decorable_zone(18, ZoneType::HOUSE, 8, 8);
    PlayerRegistry players;

    Player& p_rug =
            add_player_with_item(players, 1, house.id(), TilePos(1, 5), ItemType::ROUND_RUG, 3);
    Player& p_chair =
            add_player_with_item(players, 2, house.id(), TilePos(1, 6), ItemType::WOODEN_CHAIR, 2);
    Player& p_chest = add_player_with_item(players, 3, house.id(), TilePos(1, 7), ItemType::CHEST);

    // Alfombra 2x2 en (2, 2)..(3, 3) con una silla encima en (2, 2).
    ASSERT_TRUE(deco_system.place(farm, p_rug, players, house, TilePos(2, 2), ItemType::ROUND_RUG));
    // Dos alfombras no se solapan.
    EXPECT_FALSE(
            deco_system.place(farm, p_rug, players, house, TilePos(3, 3), ItemType::ROUND_RUG));
    EXPECT_TRUE(deco_system.place(farm, p_chair, players, house, TilePos(2, 2),
                                  ItemType::WOODEN_CHAIR));

    // Snapshot emite primero la alfombra y luego la silla.
    WorldSnapshot snap;
    farm.fill_snapshot(snap, 0);
    int rug_idx = -1;
    int chair_idx = -1;
    for (int i = 0; i < static_cast<int>(snap.objects.size()); ++i) {
        if (snap.objects[i].item_type == ItemType::ROUND_RUG) {
            rug_idx = i;
        } else if (snap.objects[i].item_type == ItemType::WOODEN_CHAIR) {
            chair_idx = i;
        }
    }
    ASSERT_NE(rug_idx, -1);
    ASSERT_NE(chair_idx, -1);
    EXPECT_LT(rug_idx, chair_idx);

    // No se puede sacar la alfombra desde otra esquina libre (3, 2) mientras tenga la silla encima.
    EXPECT_FALSE(deco_system.pickup(farm, p_rug, house, TilePos(3, 2)));

    // Primer pickup en (2, 2) levanta la silla; recien despues se puede levantar la alfombra.
    EXPECT_TRUE(deco_system.pickup(farm, p_chair, house, TilePos(2, 2)));
    EXPECT_EQ(p_chair.count_item(ItemType::WOODEN_CHAIR), 2u);
    EXPECT_TRUE(
            farm.has_decoration_at(house.id(), TilePos(2, 2), PlacementSurface::FLOOR_UNDERLAY));
    EXPECT_FALSE(farm.has_decoration_at(house.id(), TilePos(2, 2), PlacementSurface::FLOOR));

    EXPECT_TRUE(deco_system.pickup(farm, p_rug, house, TilePos(2, 2)));
    EXPECT_FALSE(farm.has_decoration_at(house.id(), TilePos(2, 2)));

    // Segunda alfombra en (2, 2)..(3, 3) con un cofre encima en (3, 3).
    ASSERT_TRUE(deco_system.place(farm, p_rug, players, house, TilePos(2, 2), ItemType::ROUND_RUG));
    EXPECT_TRUE(chest_system.place(farm, p_chest, players, house, TilePos(3, 3), 0));

    // Ni picando sobre el cofre ni sobre una esquina libre se saca la alfombra de abajo.
    EXPECT_FALSE(deco_system.pickup(farm, p_rug, house, TilePos(3, 3)));
    EXPECT_FALSE(deco_system.pickup(farm, p_rug, house, TilePos(2, 2)));
    EXPECT_TRUE(
            farm.has_decoration_at(house.id(), TilePos(2, 2), PlacementSurface::FLOOR_UNDERLAY));
}

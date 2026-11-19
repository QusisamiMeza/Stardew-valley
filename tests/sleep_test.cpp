#include "game/housing/player_wake_service.h"

#include <gtest/gtest.h>

#include "game/housing/bed_manager.h"
#include "game/player.h"
#include "map/zone.h"

namespace {

const uint16_t HOUSE_ZONE_ID = 1;
const uint16_t FARM_ZONE_ID = 0;

// El slot 0 del BedManager por defecto tiene la cama en (5,2) y
// el jugador despierta en (5.5, 3.5).
const TilePos BED_TILE_SLOT_0{5, 2};
const Position WAKE_POSITION_SLOT_0{5.5f, 3.5f};

// Centro de la celda de cama: posicion exactamente encima de la cama.
const Position ON_BED_POSITION{5.5f, 2.5f};

// Alguna celda de la zona house que no sea la cama.
const Position OFF_BED_POSITION{1.5f, 1.5f};

Player make_player_in_house_on_bed() {
    Player player(1, "ana", PlayerAppearance{}, HOUSE_ZONE_ID, ON_BED_POSITION);
    player.set_bed_slot(0);
    return player;
}

Player make_player_in_house_off_bed() {
    Player player(1, "ana", PlayerAppearance{}, HOUSE_ZONE_ID, OFF_BED_POSITION);
    player.set_bed_slot(0);
    return player;
}

Player make_player_in_farm() {
    Player player(1, "ana", PlayerAppearance{}, FARM_ZONE_ID, Position{3.5f, 3.5f});
    player.set_bed_slot(0);
    return player;
}

Zone make_house_zone() { return Zone(HOUSE_ZONE_ID, ZoneType::HOUSE, 0, 24, 24); }

}  // namespace

TEST(SleepTest, ConsciousPlayerOnBedRestoresFull) {
    PlayerWakeService wake_service;
    BedManager bed_manager;
    Zone house_zone = make_house_zone();
    Player player = make_player_in_house_on_bed();

    wake_service.start_new_day(player, &house_zone, bed_manager);

    EXPECT_EQ(player.get_health_percent(), 100u);
    EXPECT_EQ(player.get_energy() * 100 / player.get_max_energy(), 100u);
}

TEST(SleepTest, ConsciousPlayerOutsideHouseRestoresHalf) {
    PlayerWakeService wake_service;
    BedManager bed_manager;
    Zone house_zone = make_house_zone();
    Player player = make_player_in_farm();

    wake_service.start_new_day(player, &house_zone, bed_manager);

    EXPECT_EQ(player.get_health_percent(), 50u);
}

TEST(SleepTest, ConsciousPlayerInHouseButOffBedRestoresHalf) {
    PlayerWakeService wake_service;
    BedManager bed_manager;
    Zone house_zone = make_house_zone();
    Player player = make_player_in_house_off_bed();

    wake_service.start_new_day(player, &house_zone, bed_manager);

    EXPECT_EQ(player.get_health_percent(), 50u);
}

TEST(SleepTest, UnconsciousPlayerOnBedRestoresHalf) {
    PlayerWakeService wake_service;
    BedManager bed_manager;
    Zone house_zone = make_house_zone();
    Player player = make_player_in_house_on_bed();
    player.set_energy(0);

    wake_service.start_new_day(player, &house_zone, bed_manager);

    EXPECT_EQ(player.get_health_percent(), 50u);
}

TEST(SleepTest, PlayerWithNoBedSlotRestoresHalf) {
    PlayerWakeService wake_service;
    BedManager bed_manager;
    Zone house_zone = make_house_zone();
    Player player(1, "ana", PlayerAppearance{}, HOUSE_ZONE_ID, ON_BED_POSITION);
    // Sin llamar a set_bed_slot: el jugador no tiene cama asignada.

    wake_service.start_new_day(player, &house_zone, bed_manager);

    EXPECT_EQ(player.get_health_percent(), 50u);
}

TEST(SleepTest, PlayerWakesNextToHisBed) {
    PlayerWakeService wake_service;
    BedManager bed_manager;
    Zone house_zone = make_house_zone();
    Player player = make_player_in_farm();

    wake_service.start_new_day(player, &house_zone, bed_manager);

    EXPECT_EQ(player.zone_id(), HOUSE_ZONE_ID);
    EXPECT_FLOAT_EQ(player.position().x, WAKE_POSITION_SLOT_0.x);
    EXPECT_FLOAT_EQ(player.position().y, WAKE_POSITION_SLOT_0.y);
}


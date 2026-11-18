#include "game/housing/bed_manager.h"

#include <gtest/gtest.h>

#include "map/entity_spawn.h"
#include "map/zone.h"

TEST(BedManagerTest, InitializesWithFourBeds) {
    BedManager bed_manager;
    EXPECT_EQ(bed_manager.total_beds(), 4u);
}

TEST(BedManagerTest, AssignsConsecutiveSlotsToNewPlayers) {
    BedManager bed_manager;

    const auto slot_0 = bed_manager.assign_bed("Player1");
    const auto slot_1 = bed_manager.assign_bed("Player2");
    const auto slot_2 = bed_manager.assign_bed("Player3");
    const auto slot_3 = bed_manager.assign_bed("Player4");

    ASSERT_TRUE(slot_0.has_value());
    EXPECT_EQ(*slot_0, 0);
    ASSERT_TRUE(slot_1.has_value());
    EXPECT_EQ(*slot_1, 1);
    ASSERT_TRUE(slot_2.has_value());
    EXPECT_EQ(*slot_2, 2);
    ASSERT_TRUE(slot_3.has_value());
    EXPECT_EQ(*slot_3, 3);
}

TEST(BedManagerTest, ReassigningSamePlayerReturnsSameSlot) {
    BedManager bed_manager;

    const auto first_assignment = bed_manager.assign_bed("Farmer");
    const auto second_assignment = bed_manager.assign_bed("Farmer");

    ASSERT_TRUE(first_assignment.has_value());
    ASSERT_TRUE(second_assignment.has_value());
    EXPECT_EQ(*first_assignment, 0);
    EXPECT_EQ(*second_assignment, 0);
}

TEST(BedManagerTest, ExceedingBedCapacityReturnsInvalidSlot) {
    BedManager bed_manager;

    bed_manager.assign_bed("P1");
    bed_manager.assign_bed("P2");
    bed_manager.assign_bed("P3");
    bed_manager.assign_bed("P4");

    const auto slot_overflow = bed_manager.assign_bed("P5");
    EXPECT_FALSE(slot_overflow.has_value());
}

TEST(BedManagerTest, WakePositionAndBedTileMatchDesign) {
    BedManager bed_manager;

    EXPECT_EQ(bed_manager.get_bed_tile(0), (TilePos{5, 2}));
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(0).x, 5.5f);
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(0).y, 3.5f);

    EXPECT_EQ(bed_manager.get_bed_tile(1), (TilePos{4, 2}));
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(1).x, 4.5f);
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(1).y, 3.5f);

    EXPECT_EQ(bed_manager.get_bed_tile(2), (TilePos{3, 2}));
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(2).x, 3.5f);
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(2).y, 3.5f);

    EXPECT_EQ(bed_manager.get_bed_tile(3), (TilePos{2, 2}));
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(3).x, 2.5f);
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(3).y, 3.5f);
}

TEST(BedManagerTest, RegisterBedAssignmentRestoresSavedSlot) {
    BedManager bed_manager;

    bed_manager.register_bed_assignment(2, "VeteranPlayer");
    const auto veteran_slot = bed_manager.find_bed_by_player("VeteranPlayer");
    ASSERT_TRUE(veteran_slot.has_value());
    EXPECT_EQ(*veteran_slot, 2);

    // Un nuevo jugador toma el primer slot libre (0, no 2)
    const auto new_player_slot = bed_manager.assign_bed("Newbie");
    ASSERT_TRUE(new_player_slot.has_value());
    EXPECT_EQ(*new_player_slot, 0);
}

TEST(BedManagerTest, InitializesFromZoneWithBedEntity) {
    Zone house_zone(1, ZoneType::HOUSE, 0, 24, 24);
    house_zone.add_entity(
            EntitySpawn{EntityKind::BED, 17.5f, 7.5f, 0, 0.0f, 0.0f, "", "cabin/bed/bed.png"});

    BedManager bed_manager;
    bed_manager.initialize(&house_zone);

    EXPECT_EQ(bed_manager.get_bed_tile(0), (TilePos{17, 7}));
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(0).x, 17.5f);
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(0).y, 8.5f);

    EXPECT_EQ(bed_manager.get_bed_tile(1), (TilePos{16, 7}));
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(1).x, 16.5f);
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(1).y, 8.5f);
}

TEST(BedManagerTest, InitializesFromMultipleBedEntities) {
    Zone house_zone(1, ZoneType::HOUSE, 0, 24, 24);
    house_zone.add_entity(EntitySpawn{EntityKind::BED, 17.5f, 7.5f});
    house_zone.add_entity(EntitySpawn{EntityKind::BED, 14.5f, 7.5f});
    house_zone.add_entity(EntitySpawn{EntityKind::BED, 11.5f, 7.5f});
    house_zone.add_entity(EntitySpawn{EntityKind::BED, 8.5f, 7.5f});

    BedManager bed_manager;
    bed_manager.initialize(&house_zone);

    EXPECT_EQ(bed_manager.get_bed_tile(0), (TilePos{17, 7}));
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(0).x, 17.5f);
    EXPECT_EQ(bed_manager.get_bed_tile(1), (TilePos{14, 7}));
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(1).x, 14.5f);
    EXPECT_EQ(bed_manager.get_bed_tile(2), (TilePos{11, 7}));
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(2).x, 11.5f);
    EXPECT_EQ(bed_manager.get_bed_tile(3), (TilePos{8, 7}));
    EXPECT_FLOAT_EQ(bed_manager.get_wake_position(3).x, 8.5f);
}

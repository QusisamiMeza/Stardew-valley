#include "game/tools/tool_catalog.h"

#include <gtest/gtest.h>

namespace {

void expect_tool(const ToolCatalog& catalog, ItemType item, ToolKind kind, bool changes_inventory) {
    const std::optional<ToolSpec> spec = catalog.find(item);
    ASSERT_TRUE(spec.has_value());
    EXPECT_EQ(spec->action, PlayerAction::USE_TOOL);
    EXPECT_EQ(spec->kind, kind);
    EXPECT_EQ(spec->changes_inventory, changes_inventory);
}

}  // namespace

TEST(ToolCatalogTest, MapsToolsToTheirDispatchKind) {
    const ToolCatalog catalog;

    expect_tool(catalog, ItemType::HOE, ToolKind::TILL, false);
    expect_tool(catalog, ItemType::WATERING_CAN, ToolKind::WATER, false);
    expect_tool(catalog, ItemType::PICKAXE, ToolKind::PICKAXE, true);
    expect_tool(catalog, ItemType::SWORD, ToolKind::SWORD, true);
}

TEST(ToolCatalogTest, MapsEverySeedToPlant) {
    const ToolCatalog catalog;

    expect_tool(catalog, ItemType::STRAWBERRY_SEED, ToolKind::PLANT, true);
    expect_tool(catalog, ItemType::POTATO_SEED, ToolKind::PLANT, true);
    expect_tool(catalog, ItemType::GREEN_ONION_SEED, ToolKind::PLANT, true);
    expect_tool(catalog, ItemType::PUMPKIN_SEED, ToolKind::PLANT, true);
}

TEST(ToolCatalogTest, UnknownItemIsNotATool) {
    const ToolCatalog catalog;

    EXPECT_FALSE(catalog.find(ItemType::COAL).has_value());
}

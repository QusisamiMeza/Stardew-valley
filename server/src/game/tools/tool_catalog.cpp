#include "tool_catalog.h"

ToolCatalog::ToolCatalog():
        tools({
                {ItemType::HOE, {PlayerAction::USE_TOOL, ToolKind::TILL, false}},
                {ItemType::WATERING_CAN, {PlayerAction::USE_TOOL, ToolKind::WATER, false}},
                {ItemType::PICKAXE, {PlayerAction::USE_TOOL, ToolKind::PICKAXE, true}},
                {ItemType::SWORD, {PlayerAction::USE_TOOL, ToolKind::SWORD, true}},
                {ItemType::STRAWBERRY_SEED, {PlayerAction::USE_TOOL, ToolKind::PLANT, true}},
                {ItemType::POTATO_SEED, {PlayerAction::USE_TOOL, ToolKind::PLANT, true}},
                {ItemType::GREEN_ONION_SEED, {PlayerAction::USE_TOOL, ToolKind::PLANT, true}},
                {ItemType::PUMPKIN_SEED, {PlayerAction::USE_TOOL, ToolKind::PLANT, true}},
                {ItemType::CHEST, {PlayerAction::USE_TOOL, ToolKind::PLACE_CHEST, true}},
                {ItemType::BED, {PlayerAction::USE_TOOL, ToolKind::PLACE_BED, true}},
                {ItemType::FURNITURE_TABLE,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_CHAIR,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_LAMP,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_RUG,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_PLANT,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_PAINTING,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_VASE,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_BOX,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_SIGN,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_SMALL_BENCH,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_DECORATION,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_SHRUB,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
                {ItemType::FURNITURE_STATUE,
                 {PlayerAction::USE_TOOL, ToolKind::PLACE_FURNITURE, true}},
        }) {}

std::optional<ToolSpec> ToolCatalog::find(ItemType type) const {
    const auto it = tools.find(type);
    if (it == tools.end()) {
        return std::nullopt;
    }
    return it->second;
}

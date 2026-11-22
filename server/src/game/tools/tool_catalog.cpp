#include "tool_catalog.h"

#include "../farm/decoration.h"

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
        }) {
    for (const DecorationData& deco: all_decorations()) {
        tools[deco.item] = {PlayerAction::USE_TOOL, ToolKind::PLACE_DECORATION, true};
    }
}

std::optional<ToolSpec> ToolCatalog::find(ItemType type) const {
    const auto it = tools.find(type);
    if (it == tools.end()) {
        return std::nullopt;
    }
    return it->second;
}

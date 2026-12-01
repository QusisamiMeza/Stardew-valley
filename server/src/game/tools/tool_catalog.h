#ifndef TOOL_CATALOG_H
#define TOOL_CATALOG_H

#include <cstdint>
#include <map>
#include <optional>

#include "../../../../common/game_types.h"
#include "../../../../common/protocol/protocol_enums.h"

enum class ToolKind : uint8_t {
    TILL,
    WATER,
    PLANT,
    PICKAXE,
    SWORD,
    PLACE_CHEST,
    PLACE_FURNITURE,
    PLACE_BED
};

struct ToolSpec {
    PlayerAction action = PlayerAction::NONE;
    ToolKind kind = ToolKind::TILL;
    bool changes_inventory = false;
};

class ToolCatalog {
public:
    ToolCatalog();

    std::optional<ToolSpec> find(ItemType type) const;

private:
    std::map<ItemType, ToolSpec> tools;
};

#endif  // TOOL_CATALOG_H

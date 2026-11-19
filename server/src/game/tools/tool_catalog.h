#ifndef TOOL_CATALOG_H
#define TOOL_CATALOG_H

#include <cstdint>
#include <map>
#include <optional>

#include "../../../../common/game_types.h"
#include "../../../../common/protocol/protocol_enums.h"

enum class ToolKind : uint8_t { TILL, WATER, PLANT, PICKAXE, SWORD, PLACE_CHEST };

struct ToolSpec {
    PlayerAction action;
    ToolKind kind;
    bool changes_inventory;
};

class ToolCatalog {
public:
    ToolCatalog();

    std::optional<ToolSpec> find(ItemType type) const;

private:
    std::map<ItemType, ToolSpec> tools;
};

#endif  // TOOL_CATALOG_H

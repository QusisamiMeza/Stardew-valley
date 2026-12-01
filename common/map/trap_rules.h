#ifndef TRAP_RULES_H
#define TRAP_RULES_H

#include <optional>
#include <set>
#include <string>
#include <utility>

#include "map.h"
#include "zone.h"

class TrapRules {
public:
    TrapRules(const Map& map, const Zone& zone);

    std::optional<std::pair<int, int>> flame_target(int x, int y, const std::string& label) const;

    bool is_reserved(int x, int y) const;

    bool is_valid_flame_target(int x, int y) const;

private:
    const Zone& zone;
    std::set<std::pair<int, int>> reserved_cells;

    void reserve_portal_arrivals(const Map& map);
    void reserve_next_portal_access();
    bool has_entity_blocking_flame(int x, int y) const;
};

#endif  // TRAP_RULES_H

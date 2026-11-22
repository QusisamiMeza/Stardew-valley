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

    // Celda donde pega el lanzallamas de (x, y) con ese label: la vecina del lado al que dispara.
    // Nada si el label no es de un lanzallamas con dirección. Puede quedar fuera de la zona.
    std::optional<std::pair<int, int>> flame_target(int x, int y, const std::string& label) const;

    // La celda es la llegada de un portal que entra a la zona, o el portal next y sus vecinas
    // transitables (el acceso al nivel siguiente)
    bool is_reserved(int x, int y) const;

    // Se puede pegar fuego en la celda: está en la zona, es transitable, no está reservada y no
    // tiene un portal, un cofre ni un spawn
    bool is_valid_flame_target(int x, int y) const;

private:
    const Zone& zone;
    std::set<std::pair<int, int>> reserved_cells;

    void reserve_portal_arrivals(const Map& map);
    void reserve_next_portal_access();
    bool has_entity_blocking_flame(int x, int y) const;
};

#endif  // TRAP_RULES_H

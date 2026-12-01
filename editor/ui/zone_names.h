#ifndef ZONE_NAMES_H
#define ZONE_NAMES_H

#include <QString>
#include <map>

#include "map/zone.h"

inline const std::map<ZoneType, QString> ZONE_NAMES = {
        {ZoneType::FARM, "Granja"},
        {ZoneType::TOWN, "Pueblo"},
        {ZoneType::DUNGEON, "Mazmorra"},
        {ZoneType::BARN, "Granero"},
        {ZoneType::HOUSE, "Casa"},
        {ZoneType::COMMUNITY_CENTER, "Centro Comunitario"},
};

inline QString zone_name(const Zone& zone) {
    const auto it = ZONE_NAMES.find(zone.type());
    if (it == ZONE_NAMES.end()) {
        return "Zona";
    }

    const QString& name = it->second;
    if (zone.type() != ZoneType::DUNGEON) {
        return name;
    }

    if (zone.dungeon_level() == DUNGEON_ENTRANCE_LEVEL) {
        return name + " Entrada";
    }
    
    return QString("%1 lvl %2").arg(name).arg(zone.dungeon_level());
}

#endif  // ZONE_NAMES_H

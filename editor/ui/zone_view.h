#ifndef ZONE_VIEW_H
#define ZONE_VIEW_H

#include "map/zone.h"

class AssetsSet;
class MapEditor;
class MapScene;

class ZoneView {
public:
    ZoneView(MapScene& scene, const AssetsSet& assets, const MapEditor& editor);

    void show_actual_zone();
    void draw_tiles(const Zone& zone);

private:
    MapScene& scene;
    const AssetsSet& assets;
    const MapEditor& editor;

    void draw_portals(const Zone& zone);
    void draw_entities(const Zone& zone);
};

#endif  // ZONE_VIEW_H

#include "decoration.h"

#include <algorithm>

const std::array<DecorationData, DECORATION_COUNT>& all_decorations() {
    static const std::array<DecorationData, DECORATION_COUNT> DECORATIONS = {{
            {ItemType::WOODEN_CHAIR, "Silla de madera", "silla", 35, true, true, true,
             PlacementSurface::FLOOR, 1, 1, true},
            {ItemType::WOODEN_STOOL, "Taburete de madera", "taburete", 25, true, true, true,
             PlacementSurface::FLOOR, 1, 1, true},
            {ItemType::WOODEN_BENCH, "Banquito de madera", "banquito", 30, true, true, true,
             PlacementSurface::FLOOR, 1, 1, true},
            {ItemType::ROUND_TABLE, "Mesita redonda", "mesita", 50, true, true, true,
             PlacementSurface::FLOOR, 1, 1, true},
            {ItemType::SMALL_PLANT_POT, "Maceta pequena", "maceta", 25, true, true, true,
             PlacementSurface::FLOOR, 1, 1, true},
            {ItemType::WIDE_LEAF_POT, "Maceta de hojas anchas", "maceta_hojas", 30, true, true,
             true, PlacementSurface::FLOOR, 1, 1, true},
            {ItemType::TALL_POTTED_PLANT, "Planta grande", "planta_grande", 45, true, true, true,
             PlacementSurface::FLOOR, 1, 2, true},
            {ItemType::FLOOR_LAMP, "Lampara de pie", "lampara_pie", 60, true, true, true,
             PlacementSurface::FLOOR, 1, 2, true},
            {ItemType::HANGING_LANTERN, "Farol colgante", "farol", 40, true, false, true,
             PlacementSurface::WALL, 1, 1, false},
            {ItemType::TABLE_LAMP, "Lampara de mesa", "lampara_mesa", 55, true, true, true,
             PlacementSurface::FLOOR, 1, 2, true},
            {ItemType::ROUND_RUG, "Alfombra redonda", "alfombra", 65, true, true, true,
             PlacementSurface::FLOOR_UNDERLAY, 2, 2, false},
            {ItemType::SMALL_BARREL, "Barril pequeno", "barril", 35, true, true, true,
             PlacementSurface::FLOOR, 1, 1, true},
            {ItemType::COW_PAINTING, "Cuadro de vaca", "cuadro_vaca", 70, true, false, true,
             PlacementSurface::WALL, 2, 1, false},
            {ItemType::PIG_PAINTING, "Cuadro de cerdo", "cuadro_cerdo", 70, true, false, true,
             PlacementSurface::WALL, 2, 1, false},
            {ItemType::FISH_PLAQUE, "Placa de pez", "placa_pez", 60, true, false, true,
             PlacementSurface::WALL, 2, 1, false},
            {ItemType::WALL_CLOCK, "Reloj de pared", "reloj", 55, true, false, true,
             PlacementSurface::WALL, 1, 1, false},
            {ItemType::ANVIL_DECOR, "Yunque", "yunque", 80, true, true, true,
             PlacementSurface::FLOOR, 1, 1, true},
            {ItemType::DECORATIVE_PICKAXE, "Pico decorativo", "pico_decorativo", 45, true, false,
             true, PlacementSurface::WALL, 1, 1, false},
            {ItemType::BROOM_DECOR, "Escoba", "escoba", 20, true, true, true,
             PlacementSurface::FLOOR, 1, 1, true},
            {ItemType::PUMPKIN_LANTERN, "Calabaza linterna", "calabaza_linterna", 40, true, true,
             true, PlacementSurface::FLOOR, 1, 1, true},
            {ItemType::POTTED_CACTUS, "Cactus en maceta", "cactus", 45, true, true, true,
             PlacementSurface::FLOOR, 1, 2, true},
    }};
    return DECORATIONS;
}

const DecorationData* decoration_by_item(ItemType item) {
    const auto& decorations = all_decorations();
    const auto it = std::find_if(decorations.begin(), decorations.end(),
                                 [item](const DecorationData& deco) { return deco.item == item; });
    return it == decorations.end() ? nullptr : &(*it);
}

bool is_decoration(ItemType item) { return decoration_by_item(item) != nullptr; }

PlacedDecoration::PlacedDecoration(uint32_t id, TilePos anchor, uint16_t zone_id,
                                   const DecorationData& data):
        id(id),
        anchor(anchor),
        zone_id(zone_id),
        item(data.item),
        surface(data.surface),
        footprint_w(data.footprint_w),
        footprint_h(data.footprint_h),
        solid(data.surface == PlacementSurface::FLOOR && data.is_solid),
        bodies() {
    if (!solid) {
        return;
    }

    bodies.reserve(static_cast<std::size_t>(footprint_w) * footprint_h);
    for (uint8_t dy = 0; dy < footprint_h; ++dy) {
        for (uint8_t dx = 0; dx < footprint_w; ++dx) {
            const TilePos cell(static_cast<uint16_t>(anchor.x + dx),
                               static_cast<uint16_t>(anchor.y + dy));
            bodies.push_back(tile_body(cell, zone_id));
        }
    }
}

bool PlacedDecoration::covers(uint16_t target_zone_id, TilePos cell) const {
    if (zone_id != target_zone_id) {
        return false;
    }
    return cell.x >= anchor.x && cell.x < anchor.x + footprint_w && cell.y >= anchor.y &&
           cell.y < anchor.y + footprint_h;
}

bool PlacedDecoration::overlaps(uint16_t target_zone_id, TilePos other_anchor, uint8_t other_w,
                                uint8_t other_h) const {
    if (zone_id != target_zone_id) {
        return false;
    }
    const bool separated_x =
            anchor.x + footprint_w <= other_anchor.x || other_anchor.x + other_w <= anchor.x;
    const bool separated_y =
            anchor.y + footprint_h <= other_anchor.y || other_anchor.y + other_h <= anchor.y;
    return !separated_x && !separated_y;
}

void PlacedDecoration::collect_bodies(std::vector<const Body*>& out) const {
    for (const Body& body: bodies) {
        // cppcheck-suppress useStlAlgorithm
        out.push_back(&body);
    }
}

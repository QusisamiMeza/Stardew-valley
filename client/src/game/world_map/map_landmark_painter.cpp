#include "map_landmark_painter.h"

#include <algorithm>

namespace {
constexpr int PADDING_X = 3;
constexpr int PADDING_Y = 2;
constexpr int GAP = 4;
constexpr SDL_Color BACKGROUND{60, 30, 10, 255};
constexpr SDL_Color CREAM{255, 228, 161, 255};
}  // namespace

MapLandmarkPainter::MapLandmarkPainter(const Map& game_map, const WorldMapData& data,
                                       TextRenderer& text):
        text(text) {
    for (const Zone& zone: game_map.zones()) {
        if (zone.type() == ZoneType::FARM) {
            add("Granja", data.locate(zone.type(), zone.width() / 2.0f, zone.height() / 2.0f));
        }
        for (const EntitySpawn& entity: zone.entities()) {
            if (entity.kind == EntityKind::NPC && entity.label == MERCHANT_PIERRE_LABEL) {
                add("Mercado", data.locate(zone.type(), entity.x, entity.y));
            }
        }
    }
    add("Mazmorra", data.locate(ZoneType::DUNGEON, 0, 0));
    add("C. comunitario", data.locate(ZoneType::COMMUNITY_CENTER, 0, 0));
}

void MapLandmarkPainter::add(const std::string& name, const std::optional<SDL2pp::Point>& pixel) {
    if (pixel) {
        landmarks.push_back({name, *pixel});
    }
}

void MapLandmarkPainter::draw(SDL2pp::Renderer& renderer, const SDL2pp::Rect& image_area,
                              const SDL2pp::Point& image_size) const {
    std::vector<SDL2pp::Rect> placed;
    for (const Landmark& landmark: landmarks) {
        const SDL2pp::Point anchor(image_area.x + landmark.pixel.x * image_area.w / image_size.x,
                                   image_area.y + landmark.pixel.y * image_area.h / image_size.y);
        SDL2pp::Rect box = label_box(landmark.name, anchor, image_area);

        // Mientras pise a una ya dibujada, sube
        while (std::any_of(placed.begin(), placed.end(),
                           [&box](const SDL2pp::Rect& other) { return box.Intersects(other); })) {
            box.y -= box.h + GAP / 2;
        }
        draw_label(renderer, landmark.name, box);
        placed.push_back(box);
    }
}

SDL2pp::Rect MapLandmarkPainter::label_box(const std::string& name, const SDL2pp::Point& anchor,
                                           const SDL2pp::Rect& image_area) const {
    const int w = text.width_of(name) + 2 * PADDING_X;
    const int h = text.height() + 2 * PADDING_Y;
    const int x =
            std::max(image_area.x, std::min(anchor.x - w / 2, image_area.x + image_area.w - w));
    return SDL2pp::Rect(x, anchor.y - h - GAP, w, h);
}

void MapLandmarkPainter::draw_label(SDL2pp::Renderer& renderer, const std::string& name,
                                    const SDL2pp::Rect& box) const {
    renderer.SetDrawColor(BACKGROUND.r, BACKGROUND.g, BACKGROUND.b, BACKGROUND.a);
    renderer.FillRect(box);
    renderer.SetDrawColor(CREAM.r, CREAM.g, CREAM.b, CREAM.a);
    renderer.DrawRect(box);
    text.draw(name, box.x + PADDING_X, box.y + PADDING_Y, CREAM);
}

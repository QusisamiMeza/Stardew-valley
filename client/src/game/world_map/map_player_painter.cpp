#include "map_player_painter.h"

#include <algorithm>
#include <map>
#include <utility>

namespace {
constexpr int DOT_SIZE = 8;
constexpr int NAME_HEIGHT = 16;
constexpr SDL_Color LOCAL_DOT{220, 50, 50, 255};
constexpr SDL_Color OTHER_DOT{255, 255, 255, 255};
constexpr SDL_Color DOT_BORDER{0, 0, 0, 255};
}  // namespace

MapPlayerPainter::MapPlayerPainter(const Map& game_map, const WorldMapData& data,
                                   const NameTagPainter& name_tags, uint32_t local_player_id):
        game_map(game_map), data(data), name_tags(name_tags), local_player_id(local_player_id) {}

void MapPlayerPainter::draw(SDL2pp::Renderer& renderer, const std::vector<PlayerSnapshot>& players,
                            const SDL2pp::Rect& image_area, const SDL2pp::Point& image_size) const {

    std::vector<PlayerSnapshot> ordered = players;
    std::stable_partition(ordered.begin(), ordered.end(), [this](const PlayerSnapshot& player) {
        return player.player_id != local_player_id;
    });

    std::map<std::pair<int, int>, int> names_at;

    for (const PlayerSnapshot& player: ordered) {
        const Zone* zone = game_map.find_zone(player.zone_id);
        if (zone == nullptr) {
            continue;
        }
        const auto pixel = data.locate(zone->type(), player.pos_x, player.pos_y);
        if (!pixel) {
            continue;
        }

        const SDL2pp::Point point(image_area.x + pixel->x * image_area.w / image_size.x,
                                  image_area.y + pixel->y * image_area.h / image_size.y);
        const bool is_local = player.player_id == local_player_id;
        draw_dot(renderer, point, is_local);

        const int lines = ++names_at[{point.x, point.y}];
        name_tags.draw(
                player.name,
                SDL2pp::Point(point.x, point.y + DOT_SIZE / 2 + 1 + (lines - 1) * NAME_HEIGHT),
                is_local);
    }
}

void MapPlayerPainter::draw_dot(SDL2pp::Renderer& renderer, const SDL2pp::Point& center,
                                bool is_local) const {
    const SDL2pp::Rect dot(center.x - DOT_SIZE / 2, center.y - DOT_SIZE / 2, DOT_SIZE, DOT_SIZE);
    renderer.SetDrawColor(DOT_BORDER.r, DOT_BORDER.g, DOT_BORDER.b, DOT_BORDER.a);
    renderer.FillRect(SDL2pp::Rect(dot.x - 1, dot.y - 1, dot.w + 2, dot.h + 2));

    const SDL_Color color = is_local ? LOCAL_DOT : OTHER_DOT;
    renderer.SetDrawColor(color.r, color.g, color.b, color.a);
    renderer.FillRect(dot);
}

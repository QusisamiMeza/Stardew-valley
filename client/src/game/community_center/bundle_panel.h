#ifndef BUNDLE_PANEL_H
#define BUNDLE_PANEL_H

#include <map>
#include <optional>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../render/close_button.h"
#include "../render/menu_button.h"
#include "../render/nine_slice.h"
#include "../render/text_renderer.h"
#include "messages/community_center_status.h"

class BundlePanel {
public:
    BundlePanel(SDL2pp::Texture& panel, SDL2pp::Texture& slot_frame, SDL2pp::Texture& minus_icon,
                SDL2pp::Texture& plus_icon, SDL2pp::Texture& close_icon, TextRenderer& text);

    void open(BundleType type);
    void close();
    bool is_open() const;
    std::optional<BundleType> current() const;

    void draw(SDL2pp::Renderer& renderer, const CommunityCenterStatus& status);

    bool adjust_amount(int x, int y);  // true si el click cayó en un + o un -
    bool hit_donate(int x, int y) const;
    const std::map<ItemType, uint32_t>& amounts() const;
    void clear_amounts();

    void append_gold(const std::string& typed);
    void erase_gold();
    std::optional<uint32_t> take_gold();
    bool hit_close(int x, int y) const;

private:
    struct Row {
        std::string text;
        bool done;
    };

    struct ItemControl {
        ItemType item;
        uint32_t remaining;
        SDL2pp::Rect minus;
        SDL2pp::Rect plus;
    };

    NineSlice frame;
    NineSlice field_frame;
    SDL2pp::Texture& minus_icon;
    SDL2pp::Texture& plus_icon;
    TextRenderer& text;
    std::optional<BundleType> opened;
    std::map<ItemType, uint32_t> selected;
    std::vector<ItemControl> controls;
    std::string gold_draft;
    CloseButton close_button;
    MenuButton donate_button;
    bool gold_field_shown = false;

    std::vector<Row> rows_of(const BundleStatus& bundle) const;
    // Devuelve la y donde terminan las filas
    int draw_rows(const std::vector<Row>& rows, const SDL2pp::Rect& area, int first_row_y);
    // Devuelve la y donde termina el campo
    int draw_gold_field(SDL2pp::Renderer& renderer, const SDL2pp::Rect& area, int top);
    void draw_controls(SDL2pp::Renderer& renderer, const BundleStatus& bundle,
                       const SDL2pp::Rect& area, int first_row_y);
};

#endif  // BUNDLE_PANEL_H

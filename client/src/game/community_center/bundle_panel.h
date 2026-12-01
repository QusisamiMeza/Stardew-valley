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

    // Abre el panel de esa mision con las cantidades en cero
    void open(BundleType type);
    // Cierra el panel y descarta lo elegido
    void close();
    // true si hay una mision abierta
    bool is_open() const;
    // Mision abierta, nullopt si el panel esta cerrado
    std::optional<BundleType> current() const;

    // Dibuja el estado de la mision abierta y sus controles
    void draw(SDL2pp::Renderer& renderer, const CommunityCenterStatus& status);

    // Suma o resta uno si el click cae en un + o un -, true si cayo
    bool adjust_amount(int x, int y);
    // true si el click cae en el boton Donar
    bool hit_donate(int x, int y) const;
    // Cantidad elegida de cada item para donar
    const std::map<ItemType, uint32_t>& amounts() const;
    // Vuelve a cero las cantidades elegidas
    void clear_amounts();

    // Agrega al campo de oro los digitos de lo tipeado
    void append_gold(const std::string& typed);
    // Borra el ultimo digito del campo de oro
    void erase_gold();
    // Devuelve el oro escrito y vacia el campo, nullopt si no hay
    std::optional<uint32_t> take_gold();
    // true si el click cae en la X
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

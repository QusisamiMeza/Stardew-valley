#ifndef BUNDLE_PANEL_H
#define BUNDLE_PANEL_H

#include <optional>
#include <string>
#include <vector>

#include <SDL2pp/SDL2pp.hh>

#include "../render/nine_slice.h"
#include "../render/text_renderer.h"
#include "messages/community_center_status.h"

class BundlePanel {
public:
    BundlePanel(SDL2pp::Texture& panel, TextRenderer& text);

    void open(BundleType type);
    void close();
    bool is_open() const;

    void draw(SDL2pp::Renderer& renderer, const CommunityCenterStatus& status) const;

private:
    struct Row {
        std::string text;
        bool done;
    };

    NineSlice frame;
    TextRenderer& text;
    std::optional<BundleType> opened;

    std::vector<Row> rows_of(const BundleStatus& bundle) const;
};

#endif  // BUNDLE_PANEL_H

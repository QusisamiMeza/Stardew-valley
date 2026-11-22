#include "bundle_panel.h"

#include <algorithm>
#include <map>

#include "../../constants.h"

namespace {
constexpr int CORNER = 10;
constexpr int STRETCH = 16;
constexpr int PANEL_W = 480;
constexpr int PADDING = 32;
constexpr int TITLE_GAP = 44;
constexpr int ROW_H = 28;
constexpr SDL_Color BROWN{60, 30, 10, 255};
constexpr SDL_Color GREEN{30, 110, 30, 255};

const std::map<BundleType, std::string> TITLE = {
        {BundleType::CROPS, "Mision de cultivos"},
        {BundleType::METALS, "Mision de metales"},
        {BundleType::ANIMAL_PRODUCTS, "Mision de productos animales"},
        {BundleType::COMBAT, "Mision de pelea"},
        {BundleType::MONEY, "Mision de dinero"},
};

const std::map<ItemType, std::string> ITEM_NAME = {
        {ItemType::STRAWBERRY, "Frutilla"}, {ItemType::GREEN_ONION, "Cebolla de verdeo"},
        {ItemType::POTATO, "Papa"},         {ItemType::PUMPKIN, "Calabaza"},
        {ItemType::COAL, "Carbon"},         {ItemType::LAPIS, "Lapislazuli"},
        {ItemType::SILVER, "Plata"},        {ItemType::GOLD, "Oro"},
        {ItemType::MILK, "Leche"},          {ItemType::EGG, "Huevo"},
};

const std::map<Quality, std::string> QUALITY_SUFFIX = {
        {Quality::GOOD, " (buena+)"},
        {Quality::EXCELLENT, " (excelente+)"},
        {Quality::AMAZING, " (increible+)"},
        {Quality::PERFECT, " (perfecta)"},
};

const std::map<EnemyType, std::string> COMBAT_GOAL = {
        {EnemyType::SKELETON, "3 esqueletos en salas seguidas"},
        {EnemyType::MALE_VAMPIRE, "2 vampiros de la misma pareja"},
        {EnemyType::ORC, "4 orcos del mismo grupo"},
        {EnemyType::SKULL, "Calavera sin recibir golpes"},
};

std::string progress(uint32_t done, uint32_t required) {
    return std::to_string(done) + "/" + std::to_string(required);
}
}  // namespace

BundlePanel::BundlePanel(SDL2pp::Texture& panel, TextRenderer& text):
        frame(panel, CORNER, STRETCH, SPRITE_SCALE), text(text) {}

void BundlePanel::open(BundleType type) { opened = type; }
void BundlePanel::close() { opened.reset(); }
bool BundlePanel::is_open() const { return opened.has_value(); }

std::vector<BundlePanel::Row> BundlePanel::rows_of(const BundleStatus& bundle) const {
    std::vector<Row> rows;
    for (const BundleItemStatus& item: bundle.items) {
        std::string name = ITEM_NAME.at(item.item_type);
        const auto quality = QUALITY_SUFFIX.find(item.minimum_quality);
        if (quality != QUALITY_SUFFIX.end()) {
            name += quality->second;
        }
        rows.push_back({name + "   " + progress(item.donated_quantity, item.required_quantity),
                        item.remaining_quantity == 0});
    }
    if (bundle.required_gold > 0) {
        rows.push_back({"Oro   " + progress(bundle.donated_gold, bundle.required_gold),
                        bundle.remaining_gold == 0});
    }
    for (const CombatRequirementStatus& goal: bundle.combat_requirements) {
        // cppcheck-suppress useStlAlgorithm
        rows.push_back({COMBAT_GOAL.at(goal.enemy_type), goal.is_completed});
    }
    return rows;
}

void BundlePanel::draw(SDL2pp::Renderer& renderer, const CommunityCenterStatus& status) const {
    if (!opened) {
        return;
    }
    const auto bundle = std::find_if(status.bundles.begin(), status.bundles.end(),
                                     [this](const BundleStatus& b) { return b.type == *opened; });
    if (bundle == status.bundles.end()) {
        return;
    }

    const std::vector<Row> rows = rows_of(*bundle);
    const int height = 2 * PADDING + TITLE_GAP + (static_cast<int>(rows.size()) + 1) * ROW_H;
    const SDL2pp::Point view = renderer.GetOutputSize();
    const SDL2pp::Rect area((view.x - PANEL_W) / 2, (view.y - height) / 2, PANEL_W, height);
    frame.draw(renderer, area);

    const std::string& title = TITLE.at(*opened);
    text.draw(title, area.x + (area.w - text.width_of(title)) / 2, area.y + PADDING, BROWN);

    int y = area.y + PADDING + TITLE_GAP;
    for (const Row& row: rows) {
        text.draw(row.text, area.x + PADDING, y, row.done ? GREEN : BROWN);
        if (row.done) {
            text.draw("OK", area.x + area.w - PADDING - text.width_of("OK"), y, GREEN);
        }
        y += ROW_H;
    }

    const std::string state = bundle->is_completed ? "Completado" : "Pendiente";
    text.draw(state, area.x + (area.w - text.width_of(state)) / 2, y,
              bundle->is_completed ? GREEN : BROWN);
}

#include "bundle_panel.h"

#include <algorithm>
#include <cctype>
#include <map>

#include "../../constants.h"

namespace {
constexpr int CORNER = 10;
constexpr int STRETCH = 16;
constexpr int PADDING = 32;
constexpr int TITLE_GAP = 44;
constexpr int ROW_H = 28;
constexpr SDL_Color BROWN{60, 30, 10, 255};
constexpr SDL_Color GREEN{30, 110, 30, 255};
constexpr SDL_Color FAINT_BROWN{150, 120, 90, 255};  // estado "Pendiente"

constexpr int PANEL_W = 600;
constexpr int ICON_SIZE = 24;
constexpr int AMOUNT_W = 40;
constexpr int BUTTON_W = 160;
constexpr int BUTTON_H = 44;
constexpr int BUTTON_GAP = 12;
constexpr int SLOT_CORNER = 1;
constexpr int SLOT_STRETCH = 14;
constexpr int SLOT_SCALE = 3;

constexpr int FIELD_W = 220;
constexpr std::size_t MAX_GOLD_DIGITS = 5;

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

BundlePanel::BundlePanel(SDL2pp::Texture& panel, SDL2pp::Texture& slot_frame,
                         SDL2pp::Texture& minus_icon, SDL2pp::Texture& plus_icon,
                         SDL2pp::Texture& close_icon, TextRenderer& text):
        frame(panel, CORNER, STRETCH, SPRITE_SCALE),
        button_frame(slot_frame, SLOT_CORNER, SLOT_STRETCH, SLOT_SCALE),
        minus_icon(minus_icon),
        plus_icon(plus_icon),
        close_button(close_icon),
        text(text) {}

void BundlePanel::open(BundleType type) {
    opened = type;
    selected.clear();
    gold_draft.clear();
}

void BundlePanel::close() {
    opened.reset();
    selected.clear();
    controls.clear();
    donate_button = SDL2pp::Rect();
    gold_draft.clear();
    close_button.hide();
    gold_field_shown = false;
}

std::optional<BundleType> BundlePanel::current() const { return opened; }

const std::map<ItemType, uint32_t>& BundlePanel::amounts() const { return selected; }

void BundlePanel::clear_amounts() { selected.clear(); }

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

void BundlePanel::draw(SDL2pp::Renderer& renderer, const CommunityCenterStatus& status) {
    if (!opened) {
        return;
    }
    const auto bundle = std::find_if(status.bundles.begin(), status.bundles.end(),
                                     [this](const BundleStatus& b) { return b.type == *opened; });

    if (bundle == status.bundles.end()) {
        return;
    }

    const bool accepts_gold = bundle->remaining_gold > 0;
    gold_field_shown = accepts_gold;
    const bool accepts_items =
            std::any_of(bundle->items.begin(), bundle->items.end(),
                        [](const BundleItemStatus& item) { return item.remaining_quantity > 0; });
    const bool can_donate = accepts_gold || accepts_items;

    const std::vector<Row> rows = rows_of(*bundle);
    int height = 2 * PADDING + TITLE_GAP + static_cast<int>(rows.size()) * ROW_H;

    if (accepts_gold) {
        height += BUTTON_GAP + BUTTON_H;
    }

    if (can_donate) {
        height += BUTTON_GAP + BUTTON_H;
    }

    const SDL2pp::Point view = renderer.GetOutputSize();
    const SDL2pp::Rect area((view.x - PANEL_W) / 2, (view.y - height) / 2, PANEL_W, height);
    frame.draw(renderer, area);
    close_button.draw(renderer, area);

    const std::string& title = TITLE.at(*opened);
    text.draw(title, area.x + (area.w - text.width_of(title)) / 2, area.y + PADDING, BROWN);

    const int first_row_y = area.y + PADDING + TITLE_GAP;
    int y = first_row_y;
    for (const Row& row: rows) {
        text.draw(row.text, area.x + PADDING, y, row.done ? GREEN : BROWN);
        if (row.done) {
            text.draw("OK", area.x + area.w - PADDING - text.width_of("OK"), y, GREEN);
        }
        y += ROW_H;
    }

    draw_controls(renderer, *bundle, area, first_row_y);

    const std::string state = bundle->is_completed ? "Completado" : "Pendiente";
    text.draw(state, area.x + PADDING, area.y + PADDING,
              bundle->is_completed ? GREEN : FAINT_BROWN);
    int bottom = y;

    if (accepts_gold) {
        const SDL2pp::Rect field(area.x + (area.w - FIELD_W) / 2, bottom + BUTTON_GAP, FIELD_W,
                                 BUTTON_H);
        button_frame.draw(renderer, field);
        const std::string shown = gold_draft + "_";  // "_" hace de cursor
        text.draw(shown, field.x + (FIELD_W - text.width_of(shown)) / 2,
                  field.y + (BUTTON_H - text.height()) / 2, BROWN);
        bottom = field.y + BUTTON_H;
    }

    donate_button = SDL2pp::Rect();
    if (can_donate) {
        donate_button = SDL2pp::Rect(area.x + (area.w - BUTTON_W) / 2, bottom + BUTTON_GAP,
                                     BUTTON_W, BUTTON_H);
        button_frame.draw(renderer, donate_button);
        const std::string label = "Donar";
        text.draw(label, donate_button.x + (BUTTON_W - text.width_of(label)) / 2,
                  donate_button.y + (BUTTON_H - text.height()) / 2, BROWN);
    }
}

bool BundlePanel::adjust_amount(int x, int y) {
    const SDL2pp::Point click(x, y);
    for (const ItemControl& control: controls) {
        uint32_t& amount = selected[control.item];
        if (control.plus.Contains(click)) {
            amount = std::min(amount + 1, control.remaining);
            return true;
        }
        if (control.minus.Contains(click)) {
            amount = amount > 0 ? amount - 1 : 0;
            return true;
        }
    }
    return false;
}

bool BundlePanel::hit_donate(int x, int y) const {
    return donate_button.Contains(SDL2pp::Point(x, y));
}

void BundlePanel::draw_controls(SDL2pp::Renderer& renderer, const BundleStatus& bundle,
                                const SDL2pp::Rect& area, int first_row_y) {
    controls.clear();
    const int right = area.x + area.w - PADDING;
    int y = first_row_y;
    for (const BundleItemStatus& item: bundle.items) {
        if (item.remaining_quantity > 0) {
            ItemControl control{
                    item.item_type, item.remaining_quantity,
                    SDL2pp::Rect(right - 2 * ICON_SIZE - AMOUNT_W, y, ICON_SIZE, ICON_SIZE),
                    SDL2pp::Rect(right - ICON_SIZE, y, ICON_SIZE, ICON_SIZE)};

            uint32_t& amount = selected[item.item_type];
            amount = std::min(amount, item.remaining_quantity);

            renderer.Copy(minus_icon, SDL2pp::NullOpt, control.minus);
            renderer.Copy(plus_icon, SDL2pp::NullOpt, control.plus);
            const std::string number = std::to_string(amount);
            text.draw(number, control.minus.x + ICON_SIZE + (AMOUNT_W - text.width_of(number)) / 2,
                      y, BROWN);
            controls.push_back(control);
        }
        y += ROW_H;
    }
}

void BundlePanel::append_gold(const std::string& typed) {
    if (!gold_field_shown) {
        return;
    }

    for (const char c: typed) {
        if (std::isdigit(static_cast<unsigned char>(c)) && gold_draft.size() < MAX_GOLD_DIGITS) {
            gold_draft += c;
        }
    }
}

void BundlePanel::erase_gold() {
    if (!gold_draft.empty()) {
        gold_draft.pop_back();
    }
}

std::optional<uint32_t> BundlePanel::take_gold() {
    const std::string typed = gold_draft;
    gold_draft.clear();
    if (!gold_field_shown || typed.empty() || std::stoul(typed) == 0) {
        return std::nullopt;
    }
    return static_cast<uint32_t>(std::stoul(typed));
}

bool BundlePanel::hit_close(int x, int y) const { return close_button.hit(x, y); }

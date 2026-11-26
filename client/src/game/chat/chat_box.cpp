#include "chat_box.h"

#include <algorithm>
#include <functional>
#include <sstream>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {
constexpr int BOX_WIDTH_PX = 420;
constexpr int MARGIN_PX = 0;
constexpr int PAD_PX = 4;
constexpr int SEPARATOR_PX = 3;
constexpr std::size_t MAX_VISIBLE_LINES = 8;
constexpr std::size_t MAX_HISTORY = 100;
constexpr SDL_Color INPUT_COLOR{255, 255, 255, 255};
constexpr SDL_Color HINT_COLOR{170, 170, 170, 255};
constexpr SDL_Color BACKGROUND_COLOR{0, 0, 0, 150};
constexpr SDL_Color LINE_COLOR{255, 255, 255, 120};
constexpr int SCROLLBAR_WIDTH_PX = 4;
constexpr int TEXT_WIDTH_PX = BOX_WIDTH_PX - 3 * PAD_PX - SCROLLBAR_WIDTH_PX;
constexpr int LINES_PER_STEP = 2;

// Duplica MAX_CHAT_MESSAGE_LENGTH del server (mismo motivo que INVENTORY_SLOTS)
constexpr std::size_t MAX_DRAFT_BYTES = 200;

const std::unordered_map<ChatMessageType, SDL_Color> COLOR{
        {ChatMessageType::PUBLIC, {255, 255, 255, 255}},
        {ChatMessageType::PRIVATE, {255, 150, 255, 255}},
        {ChatMessageType::NPC_COMMAND, {255, 220, 100, 255}},
        {ChatMessageType::SYSTEM_INFO, {150, 220, 255, 255}},
};

const std::unordered_map<ChatMessageType, std::function<std::string(const ChatMessage&)>> FORMAT{
        {ChatMessageType::PUBLIC,
         [](const ChatMessage& m) { return m.sender_name + ": " + m.message; }},
        {ChatMessageType::PRIVATE,
         [](const ChatMessage& m) {
             return "[Privado] " + m.sender_name + " > " + m.target_name + ": " + m.message;
         }},
        {ChatMessageType::NPC_COMMAND,
         [](const ChatMessage& m) { return m.sender_name + ": " + m.message; }},
        {ChatMessageType::SYSTEM_INFO,
         [](const ChatMessage& m) { return "[" + m.sender_name + "] " + m.message; }},
};

bool is_continuation(char c) { return (static_cast<unsigned char>(c) & 0xC0) == 0x80; }

std::size_t char_length(const std::string& text, std::size_t pos) {
    std::size_t next = pos + 1;
    while (next < text.size() && is_continuation(text[next])) {
        ++next;
    }
    return next - pos;
}

// Parte `line` en renglones de a lo sumo `max_width` px, cortando en espacios si puede.
std::vector<std::string> wrap(const TextRenderer& text, const std::string& line, int max_width) {
    std::vector<std::string> result;
    std::string current;

    std::size_t pos = 0;
    while (pos < line.size()) {
        const std::size_t length = char_length(line, pos);
        const std::string ch = line.substr(pos, length);
        pos += length;

        if (current.empty() && ch == " ") {
            continue;
        }

        if (!current.empty() && text.width_of(current + ch) > max_width) {
            std::string carry;
            const std::size_t space = current.rfind(' ');
            if (space != std::string::npos) {
                carry = current.substr(space + 1);
                current.erase(space);
            }
            result.push_back(current);
            current = carry;
        }
        current += ch;
    }

    if (!current.empty()) {
        result.push_back(current);
    }
    return result;
}

}  // namespace

ChatBox::ChatBox(TextRenderer& text_renderer): text_renderer(text_renderer) {}

void ChatBox::add(const ChatMessage& message) {
    const auto format = FORMAT.find(message.type);
    if (format == FORMAT.end()) {
        return;
    }
    const SDL_Color color = COLOR.at(message.type);

    std::istringstream stream(format->second(message));
    std::string paragraph;
    while (std::getline(stream, paragraph)) {
        for (const std::string& piece: wrap(text_renderer, paragraph, TEXT_WIDTH_PX)) {
            lines.push_back(Line{piece, color});
            // Si se esta leyendo arriba, la vista no se mueve
            if (scroll_offset > 0) {
                ++scroll_offset;
            }
            if (lines.size() > MAX_HISTORY) {
                lines.pop_front();
            }
        }
    }
    scroll_offset = std::min(scroll_offset, max_scroll());
}

void ChatBox::draw(SDL2pp::Renderer& renderer) {
    const int line_h = text_renderer.height();
    const int box_h = box_height();
    const int text_x = MARGIN_PX + PAD_PX;

    renderer.SetDrawBlendMode(SDL_BLENDMODE_BLEND);
    renderer.SetDrawColor(BACKGROUND_COLOR.r, BACKGROUND_COLOR.g, BACKGROUND_COLOR.b,
                          BACKGROUND_COLOR.a);
    renderer.FillRect(SDL2pp::Rect(MARGIN_PX, MARGIN_PX, BOX_WIDTH_PX, box_h));

    const std::size_t shown = std::min(lines.size(), MAX_VISIBLE_LINES);
    const std::size_t end = lines.size() - scroll_offset;
    int y = MARGIN_PX + PAD_PX + static_cast<int>(MAX_VISIBLE_LINES - shown) * line_h;
    for (std::size_t i = end - shown; i < end; ++i) {
        text_renderer.draw(lines[i].text, text_x, y, lines[i].color);
        y += line_h;
    }

    draw_scrollbar(renderer);

    renderer.SetDrawColor(LINE_COLOR.r, LINE_COLOR.g, LINE_COLOR.b, LINE_COLOR.a);
    renderer.DrawLine(MARGIN_PX + PAD_PX, y + 1, MARGIN_PX + BOX_WIDTH_PX - PAD_PX - 1, y + 1);
    y += SEPARATOR_PX;

    draw_input(text_x, y);
}

void ChatBox::draw_input(int x, int y) {
    if (!opened) {
        text_renderer.draw("Enter para escribir", x, y, HINT_COLOR);
        return;
    }

    std::string shown = draft + '_';

    const int max_width = BOX_WIDTH_PX - 2 * PAD_PX;
    while (!shown.empty() && text_renderer.width_of("> " + shown) > max_width) {
        shown.erase(0, char_length(shown, 0));
    }

    text_renderer.draw("> " + shown, x, y, INPUT_COLOR);
}

void ChatBox::open() { opened = true; }

void ChatBox::close() {
    opened = false;
    draft.clear();
    scroll_offset = 0;
}

bool ChatBox::is_open() const { return opened; }

void ChatBox::append(const std::string& text) {
    if (draft.size() + text.size() <= MAX_DRAFT_BYTES) {
        draft += text;
    }
}

void ChatBox::erase_last() {
    while (!draft.empty() && is_continuation(draft.back())) {
        draft.pop_back();
    }
    if (!draft.empty()) {
        draft.pop_back();
    }
}

std::string ChatBox::take_draft() {
    std::string out = std::move(draft);
    draft.clear();
    return out;
}

void ChatBox::draw_scrollbar(SDL2pp::Renderer& renderer) const {
    if (max_scroll() == 0) {
        return;
    }
    const int visible = static_cast<int>(MAX_VISIBLE_LINES);
    const int total = static_cast<int>(lines.size());
    const int hidden_above = static_cast<int>(max_scroll() - scroll_offset);

    const int track_h = visible * text_renderer.height();
    const int thumb_h = track_h * visible / total;
    const int thumb_y = MARGIN_PX + PAD_PX +
                        (track_h - thumb_h) * hidden_above / static_cast<int>(max_scroll());
    const int thumb_x = MARGIN_PX + BOX_WIDTH_PX - PAD_PX - SCROLLBAR_WIDTH_PX;

    renderer.SetDrawColor(LINE_COLOR.r, LINE_COLOR.g, LINE_COLOR.b, LINE_COLOR.a);
    renderer.FillRect(SDL2pp::Rect(thumb_x, thumb_y, SCROLLBAR_WIDTH_PX, thumb_h));
}

int ChatBox::box_height() const {
    return static_cast<int>(MAX_VISIBLE_LINES + 1) * text_renderer.height() + 2 * PAD_PX +
           SEPARATOR_PX;
}

std::size_t ChatBox::max_scroll() const {
    return lines.size() > MAX_VISIBLE_LINES ? lines.size() - MAX_VISIBLE_LINES : 0;
}

bool ChatBox::contains(int x, int y) const {
    return x >= MARGIN_PX && x < MARGIN_PX + BOX_WIDTH_PX && y >= MARGIN_PX &&
           y < MARGIN_PX + box_height();
}

void ChatBox::scroll(int steps) {
    const int target = static_cast<int>(scroll_offset) + steps * LINES_PER_STEP;
    scroll_offset = static_cast<std::size_t>(std::clamp(target, 0, static_cast<int>(max_scroll())));
}

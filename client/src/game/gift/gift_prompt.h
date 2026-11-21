#ifndef GIFT_PROMPT_H
#define GIFT_PROMPT_H

#include <cstdint>
#include <optional>

// Estado del modo regalo
class GiftPrompt {
public:
    void open(uint32_t target_id);
    void close();
    bool is_active() const;
    std::optional<uint32_t> target() const;

private:
    std::optional<uint32_t> target_id;
};

#endif  // GIFT_PROMPT_H

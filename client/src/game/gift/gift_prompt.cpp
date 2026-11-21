#include "gift_prompt.h"

void GiftPrompt::open(uint32_t target_id) { this->target_id = target_id; }

void GiftPrompt::close() { target_id.reset(); }

bool GiftPrompt::is_active() const { return target_id.has_value(); }

std::optional<uint32_t> GiftPrompt::target() const { return target_id; }

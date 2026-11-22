#ifndef DONATION_COMMANDS_H
#define DONATION_COMMANDS_H

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "protocol_enums.h"

class DonationCommands {
public:
    std::vector<std::string> for_items(BundleType bundle,
                                       const std::map<ItemType, uint32_t>& amounts) const;
    std::string for_gold(uint32_t amount) const;
};

#endif  // DONATION_COMMANDS_H

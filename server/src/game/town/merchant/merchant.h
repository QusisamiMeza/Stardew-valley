#ifndef MERCHANT_H
#define MERCHANT_H

#include <string>

#include "../../../../../common/protocol/protocol_enums.h"
#include "../../player.h"

struct CatalogItem {
    ItemType type = ItemType::NONE;
    std::string name;
    std::string command_alias;
};

class Merchant {
public:
    virtual const std::string& get_name() const = 0;

    virtual std::string greeting() const = 0;

    virtual std::string handle_command(Player& player, const std::string& command_name,
                                       const std::string& arguments) = 0;

    virtual void advance_day() {}

    virtual ~Merchant() = default;

    Merchant(const Merchant&) = delete;
    Merchant& operator=(const Merchant&) = delete;

protected:
    Merchant() = default;
};

#endif

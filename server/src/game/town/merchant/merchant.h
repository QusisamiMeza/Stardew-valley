#ifndef MERCHANT_H
#define MERCHANT_H

#include <functional>
#include <string>

#include "../../../../../common/protocol/protocol_enums.h"
#include "../../player.h"

struct CatalogItem {
    ItemType type = ItemType::NONE;
    std::string name;
    std::string command_alias;
};

using MerchantCommandHandler = std::function<std::string(Player&, const std::string&)>;

class Merchant {
public:
    virtual const std::string& get_name() const = 0;

    virtual std::string greeting() const = 0;

    virtual std::string handle_command(Player& player, const std::string& command_name,
                                       const std::string& arguments) = 0;

    virtual ~Merchant() = default;

    // Avanza el dia (ej. rota el catalogo). Implementacion vacia por defecto
    // para los comerciantes que no necesitan hacerlo.
    virtual void advance_day() {}

    Merchant(const Merchant&) = delete;
    Merchant& operator=(const Merchant&) = delete;

protected:
    Merchant() = default;
};

#endif

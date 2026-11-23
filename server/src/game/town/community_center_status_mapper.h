#ifndef COMMUNITY_CENTER_STATUS_MAPPER_H
#define COMMUNITY_CENTER_STATUS_MAPPER_H

#include <functional>
#include <unordered_map>

#include "../../../../common/protocol/messages/community_center_status.h"
#include "../../../../common/protocol/protocol_enums.h"

#include "bundle.h"
#include "community_center.h"

class CommunityCenterStatusMapper {
public:
    CommunityCenterStatusMapper();

    CommunityCenterStatus map(const CommunityCenter& community_center) const;

    CommunityCenterStatusMapper(const CommunityCenterStatusMapper&) = delete;
    CommunityCenterStatusMapper& operator=(const CommunityCenterStatusMapper&) = delete;
    CommunityCenterStatusMapper(CommunityCenterStatusMapper&&) = default;
    CommunityCenterStatusMapper& operator=(CommunityCenterStatusMapper&&) = default;

private:
    std::unordered_map<BundleType, std::function<void(const Bundle&, BundleStatus&)>>
            bundle_mappers;

    void initialize_mappers();
    void map_item_bundle(const Bundle& bundle, BundleStatus& status) const;
    void map_money_bundle(const Bundle& bundle, BundleStatus& status) const;
    void map_combat_bundle(const Bundle& bundle, BundleStatus& status) const;
};

#endif  // COMMUNITY_CENTER_STATUS_MAPPER_H

#ifndef COMMUNITY_ROOM_H
#define COMMUNITY_ROOM_H

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "../../../../common/protocol/protocol_enums.h"

#include "bundle.h"

enum class CommunityRoomType : uint8_t {
    PANTRY = 0x01,
    BOILER_ROOM = 0x02,
    CRAFTS_ROOM = 0x03,
    VAULT = 0x04
};

class CommunityRoom {
public:
    CommunityRoom(CommunityRoomType room_type, std::string room_name);

    CommunityRoomType get_type() const;
    const std::string& get_name() const;

    void add_bundle(std::unique_ptr<Bundle> bundle);

    bool is_completed() const;

    const std::vector<std::unique_ptr<Bundle>>& get_bundles() const;
    Bundle* find_bundle(BundleType bundle_type);

    CommunityRoom(const CommunityRoom&) = delete;
    CommunityRoom& operator=(const CommunityRoom&) = delete;
    CommunityRoom(CommunityRoom&&) = default;
    CommunityRoom& operator=(CommunityRoom&&) = default;

private:
    CommunityRoomType type;
    std::string name;
    std::vector<std::unique_ptr<Bundle>> bundles;
};

#endif  // COMMUNITY_ROOM_H

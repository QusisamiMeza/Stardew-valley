#include "community_room.h"

#include <utility>

CommunityRoom::CommunityRoom(CommunityRoomType room_type, std::string room_name)
    : type(room_type), name(std::move(room_name)), bundles() {}

CommunityRoomType CommunityRoom::get_type() const { return type; }

const std::string& CommunityRoom::get_name() const { return name; }

void CommunityRoom::add_bundle(std::unique_ptr<Bundle> bundle) {
    if (bundle != nullptr) {
        bundles.push_back(std::move(bundle));
    }
}

bool CommunityRoom::is_completed() const {
    if (bundles.empty()) {
        return false;
    }
    for (const std::unique_ptr<Bundle>& bundle : bundles) {
        if (bundle == nullptr || !bundle->is_completed()) {
            return false;
        }
    }
    return true;
}

const std::vector<std::unique_ptr<Bundle>>& CommunityRoom::get_bundles() const {
    return bundles;
}

Bundle* CommunityRoom::find_bundle(BundleType bundle_type) {
    for (const std::unique_ptr<Bundle>& bundle : bundles) {
        if (bundle != nullptr && bundle->get_type() == bundle_type) {
            return bundle.get();
        }
    }
    return nullptr;
}


#ifndef BUNDLE_H
#define BUNDLE_H

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "../../../../common/protocol/protocol_enums.h"
#include "../../persistence/game_save.h"
#include "../game_event_log.h"

class PlayerRegistry;
class Farm;
class Town;

struct CommunityRewardContext {
    CommunityRewardContext(PlayerRegistry& players_ref, Farm& farm_ref, Town& town_ref,
                           GameEventLog& events_ref):
            players(players_ref), farm(farm_ref), town(town_ref), events(events_ref) {}

    PlayerRegistry& players;
    Farm& farm;
    Town& town;
    GameEventLog& events;
};

struct ItemRequirement {
    ItemType item_type;
    uint32_t required_quantity;
    uint32_t donated_quantity;
    Quality minimum_quality;
};

class Bundle {
public:
    Bundle(BundleType type, std::string name);
    virtual ~Bundle() = default;

    BundleType get_type() const;
    const std::string& get_name() const;

    virtual bool is_completed() const;
    void force_complete();
    bool is_reward_applied() const;
    // Restaura los flags persistidos sin ejecutar el premio.
    void restore_state(bool completed_status, bool reward_applied_status);

    // Persistencia del avance propio de cada tipo de bundle.
    virtual void write_progress(BundleSave& save) const;
    virtual void read_progress(const BundleSave& save);

    bool apply_reward(CommunityRewardContext& context);

    Bundle(const Bundle&) = delete;
    Bundle& operator=(const Bundle&) = delete;
    Bundle(Bundle&&) = default;
    Bundle& operator=(Bundle&&) = default;

protected:
    virtual void execute_reward(CommunityRewardContext& context) = 0;
    void set_completed(bool status);

private:
    BundleType type;
    std::string name;
    bool completed = false;
    bool reward_applied = false;
};

class ItemBundle: public Bundle {
public:
    ItemBundle(BundleType type, std::string name);

    bool donate_item(ItemType item_type, uint32_t quantity, Quality quality);
    uint32_t remaining_quantity(ItemType item_type, Quality quality) const;
    bool is_completed() const override;

    void write_progress(BundleSave& save) const override;
    void read_progress(const BundleSave& save) override;

    const std::unordered_map<ItemType, ItemRequirement>& get_requirements() const;

protected:
    void add_requirement(ItemType item_type, uint32_t quantity, Quality minimum_quality);

private:
    std::unordered_map<ItemType, ItemRequirement> requirements;
};

class CropsBundle: public ItemBundle {
public:
    CropsBundle();

protected:
    void execute_reward(CommunityRewardContext& context) override;
};

class MetalsBundle: public ItemBundle {
public:
    MetalsBundle();

protected:
    void execute_reward(CommunityRewardContext& context) override;
};

class AnimalProductsBundle: public ItemBundle {
public:
    AnimalProductsBundle();

protected:
    void execute_reward(CommunityRewardContext& context) override;
};

class MoneyBundle: public Bundle {
public:
    MoneyBundle();

    bool donate_gold(uint32_t amount);
    uint32_t remaining_gold() const;
    uint32_t get_donated_gold() const;
    uint32_t get_required_gold() const;
    bool is_completed() const override;

    void write_progress(BundleSave& save) const override;
    void read_progress(const BundleSave& save) override;

protected:
    void execute_reward(CommunityRewardContext& context) override;

private:
    const uint32_t required_gold = 10000;
    uint32_t donated_gold = 0;
};

class CombatBundle: public Bundle {
public:
    CombatBundle();

    void register_skeleton_kill(uint32_t player_id, uint8_t room_level);
    void register_vampire_kill(uint32_t player_id, uint32_t pair_id);
    void register_orc_kill(uint32_t player_id, uint32_t group_id);
    void register_skull_survived(uint32_t player_id);

    bool has_skeletons_completed() const;
    bool has_vampires_completed() const;
    bool has_orcs_completed() const;
    bool has_skull_completed() const;

    bool is_completed() const override;

    void write_progress(BundleSave& save) const override;
    void read_progress(const BundleSave& save) override;

protected:
    void execute_reward(CommunityRewardContext& context) override;

private:
    bool skeletons_completed = false;
    bool vampires_completed = false;
    bool orcs_completed = false;
    bool skull_completed = false;

    std::unordered_map<uint32_t, std::vector<uint8_t>> player_skeleton_rooms;
    std::unordered_map<uint32_t, std::unordered_map<uint32_t, uint32_t>> player_vampire_pair_kills;
    std::unordered_map<uint32_t, std::unordered_map<uint32_t, uint32_t>> player_orc_group_kills;

    bool check_consecutive_skeleton_rooms(const std::vector<uint8_t>& room_levels) const;
};

#endif  // BUNDLE_H

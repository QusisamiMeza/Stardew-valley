#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "client_protocol.h"
#include "server_protocol.h"

class ProtocolTest: public ::testing::Test {
protected:
    std::unique_ptr<ClientProtocol> client_proto;
    std::unique_ptr<ServerProtocol> server_proto;

    void SetUp() override {
        const char* test_port = "48999";

        Socket listener(test_port);

        std::optional<Socket> client_skt;
        std::thread client_thread(
                [&client_skt, test_port]() { client_skt.emplace("127.0.0.1", test_port); });

        Socket peer = listener.accept();

        client_thread.join();

        client_proto = std::make_unique<ClientProtocol>(std::move(*client_skt));
        server_proto = std::make_unique<ServerProtocol>(std::move(peer));
    }

    PlayerSnapshot make_player(uint32_t id = 42, float x = 10.5f, float y = 20.0f, uint8_t hp = 100,
                               uint8_t energy = 85, Direction dir = Direction::DOWN,
                               uint8_t action = 0, uint8_t item = 1, uint16_t zone = 0,
                               PlayerAppearance appearance = {}, uint32_t gold = 1234,
                               const std::string& name = "pandamos", bool is_fainted = false) {
        return PlayerSnapshot{.player_id = id,
                              .name = name,
                              .appearance = appearance,
                              .pos_x = x,
                              .pos_y = y,
                              .zone_id = zone,
                              .health_percent = hp,
                              .energy_percent = energy,
                              .direction = dir,
                              .current_action = action,
                              .equipped_item_id = item,
                              .gold = gold,
                              .is_fainted = is_fainted};
    }

    EnemySnapshot make_enemy(uint32_t id = 99, EnemyType type = EnemyType::SKELETON,
                             float x = 50.0f, float y = 75.0f, uint8_t hp = 60,
                             Direction dir = Direction::LEFT,
                             EnemyAction action = EnemyAction::NONE,
                             EnemyState state = EnemyState::NONE) {
        return EnemySnapshot{.enemy_id = id,
                             .zone_id = 4,
                             .type = type,
                             .pos_x = x,
                             .pos_y = y,
                             .health_percent = hp,
                             .direction = dir,
                             .action = action,
                             .state = state};
    }

    TileCropSnapshot make_tile(uint16_t x = 3, uint16_t y = 7, CropType crop = CropType::STRAWBERRY,
                               uint8_t percent = 50, bool tilled = true, bool watered = true,
                               bool thirsty = true) {
        return TileCropSnapshot{.tile_x = x,
                                .tile_y = y,
                                .crop_type = crop,
                                .growth_percent = percent,
                                .is_tilled = tilled,
                                .is_watered = watered,
                                .needs_water = thirsty};
    }

    DroppedItemSnapshot make_dropped_item(uint32_t id = 200, ItemType type = ItemType::GOLD,
                                          float x = 15.0f, float y = 30.0f) {
        return DroppedItemSnapshot{.entity_id = id, .item_type = type, .pos_x = x, .pos_y = y};
    }

    void expect_appearance_eq(const PlayerAppearance& actual, const PlayerAppearance& expected) {
        EXPECT_EQ(actual.hat, expected.hat);
        EXPECT_EQ(actual.hair, expected.hair);
        EXPECT_EQ(actual.shirt, expected.shirt);
        EXPECT_EQ(actual.pants, expected.pants);
    }

    void expect_player_eq(const PlayerSnapshot& actual, const PlayerSnapshot& expected) {
        EXPECT_EQ(actual.player_id, expected.player_id);
        EXPECT_EQ(actual.name, expected.name);
        expect_appearance_eq(actual.appearance, expected.appearance);
        EXPECT_FLOAT_EQ(actual.pos_x, expected.pos_x);
        EXPECT_FLOAT_EQ(actual.pos_y, expected.pos_y);
        EXPECT_EQ(actual.zone_id, expected.zone_id);
        EXPECT_EQ(actual.health_percent, expected.health_percent);
        EXPECT_EQ(actual.energy_percent, expected.energy_percent);
        EXPECT_EQ(actual.direction, expected.direction);
        EXPECT_EQ(actual.current_action, expected.current_action);
        EXPECT_EQ(actual.equipped_item_id, expected.equipped_item_id);
        EXPECT_EQ(actual.gold, expected.gold);
        EXPECT_EQ(actual.is_fainted, expected.is_fainted);
    }

    void expect_game_event_eq(const GameEvent& actual, const GameEvent& expected) {
        EXPECT_EQ(actual.type, expected.type);
        EXPECT_EQ(actual.actor_id, expected.actor_id);
        EXPECT_EQ(actual.zone_id, expected.zone_id);
        EXPECT_EQ(actual.tile_x, expected.tile_x);
        EXPECT_EQ(actual.tile_y, expected.tile_y);
    }
};

// ============================================================
// CREATE GAME
// ============================================================

TEST_F(ProtocolTest, CreateGame_AllFieldsRoundTrip) {
    PlayerAppearance appearance{
            .hat = 12,
            .hair = 3,
            .shirt = 5,
            .pants = 8,
    };
    CreateGame sent{.username = "user123",
                    .player_name = "FarmerJohn",
                    .appearance = appearance,
                    .game_name = "PelicanFarm",
                    .map_name = "Standard",
                    .multiplayer = true};

    client_proto->send_create_game(sent);
    EXPECT_EQ(server_proto->receive_command_type(), CommandType::CREATE_GAME);

    CreateGame received = server_proto->receive_create_game();
    EXPECT_EQ(received.username, sent.username);
    EXPECT_EQ(received.player_name, sent.player_name);
    expect_appearance_eq(received.appearance, sent.appearance);
    EXPECT_EQ(received.game_name, sent.game_name);
    EXPECT_EQ(received.map_name, sent.map_name);
    EXPECT_EQ(received.multiplayer, sent.multiplayer);
}

TEST_F(ProtocolTest, CreateGame_EmptyStringsRoundTrip) {
    CreateGame sent{.player_name = "", .game_name = "", .map_name = ""};

    client_proto->send_create_game(sent);
    server_proto->receive_command_type();

    CreateGame received = server_proto->receive_create_game();
    EXPECT_EQ(received.player_name, "");
    EXPECT_EQ(received.game_name, "");
    EXPECT_EQ(received.map_name, "");
}

TEST_F(ProtocolTest, CreateGame_LongPlayerNameRoundTrip) {
    CreateGame sent{.player_name = std::string(200, 'A'), .game_name = "Farm", .map_name = "Map"};

    client_proto->send_create_game(sent);
    server_proto->receive_command_type();

    CreateGame received = server_proto->receive_create_game();
    EXPECT_EQ(received.player_name, sent.player_name);
}

// ============================================================
// JOIN GAME
// ============================================================

TEST_F(ProtocolTest, JoinGame_AllFieldsRoundTrip) {
    PlayerAppearance appearance{
            .hat = 0,
            .hair = 4,
            .shirt = 2,
            .pants = 14,
    };
    JoinGame sent{.username = "user_join",
                  .player_name = "Pandamos",
                  .appearance = appearance,
                  .game_code = "ABC123"};

    client_proto->send_join_game(sent);
    EXPECT_EQ(server_proto->receive_command_type(), CommandType::JOIN_GAME);

    JoinGame received = server_proto->receive_join_game();
    EXPECT_EQ(received.username, sent.username);
    EXPECT_EQ(received.player_name, sent.player_name);
    expect_appearance_eq(received.appearance, sent.appearance);
    EXPECT_EQ(received.game_code, sent.game_code);
}

TEST_F(ProtocolTest, JoinGame_EmptyCodeRoundTrip) {
    JoinGame sent{.player_name = "dipa", .game_code = ""};

    client_proto->send_join_game(sent);
    server_proto->receive_command_type();

    JoinGame received = server_proto->receive_join_game();
    EXPECT_EQ(received.game_code, "");
}

// ============================================================
// MOVE INPUT
// ============================================================

TEST_F(ProtocolTest, MoveInput_PositiveDirectionRoundTrip) {
    MoveInput sent{.dir_x = 1.0f, .dir_y = 0.0f};

    client_proto->send_move_input(sent);
    EXPECT_EQ(server_proto->receive_command_type(), CommandType::MOVE_INPUT);

    MoveInput received = server_proto->receive_move_input();
    EXPECT_FLOAT_EQ(received.dir_x, sent.dir_x);
    EXPECT_FLOAT_EQ(received.dir_y, sent.dir_y);
}

TEST_F(ProtocolTest, MoveInput_NegativeDiagonalRoundTrip) {
    MoveInput sent{.dir_x = -0.707f, .dir_y = -0.707f};

    client_proto->send_move_input(sent);
    server_proto->receive_command_type();

    MoveInput received = server_proto->receive_move_input();
    EXPECT_FLOAT_EQ(received.dir_x, sent.dir_x);
    EXPECT_FLOAT_EQ(received.dir_y, sent.dir_y);
}

TEST_F(ProtocolTest, MoveInput_ZeroVectorRoundTrip) {
    MoveInput sent{.dir_x = 0.0f, .dir_y = 0.0f};

    client_proto->send_move_input(sent);
    server_proto->receive_command_type();

    MoveInput received = server_proto->receive_move_input();
    EXPECT_FLOAT_EQ(received.dir_x, 0.0f);
    EXPECT_FLOAT_EQ(received.dir_y, 0.0f);
}

// ============================================================
// ACTION
// ============================================================

TEST_F(ProtocolTest, Action_UseToolRoundTrip) {
    Action sent{.type = ActionType::USE_TOOL,
                .target_x = 12.5f,
                .target_y = 40.0f,
                .target_entity_id = 1002,
                .item_slot = 3};

    client_proto->send_action(sent);
    EXPECT_EQ(server_proto->receive_command_type(), CommandType::ACTION);

    Action received = server_proto->receive_action();
    EXPECT_EQ(received.type, sent.type);
    EXPECT_FLOAT_EQ(received.target_x, sent.target_x);
    EXPECT_FLOAT_EQ(received.target_y, sent.target_y);
    EXPECT_EQ(received.target_entity_id, sent.target_entity_id);
    EXPECT_EQ(received.item_slot, sent.item_slot);
}

TEST_F(ProtocolTest, Action_GiveGiftRoundTrip) {
    Action sent{.type = ActionType::GIVE_GIFT,
                .target_x = 5.0f,
                .target_y = 5.0f,
                .target_entity_id = 7,
                .item_slot = 0};

    client_proto->send_action(sent);
    server_proto->receive_command_type();

    Action received = server_proto->receive_action();
    EXPECT_EQ(received.type, ActionType::GIVE_GIFT);
    EXPECT_EQ(received.target_entity_id, sent.target_entity_id);
}

TEST_F(ProtocolTest, Action_InteractRoundTrip) {
    Action sent{.type = ActionType::INTERACT,
                .target_x = 0.0f,
                .target_y = 0.0f,
                .target_entity_id = 0,
                .item_slot = 0};

    client_proto->send_action(sent);
    server_proto->receive_command_type();

    Action received = server_proto->receive_action();
    EXPECT_EQ(received.type, ActionType::INTERACT);
}

// ============================================================
// CHAT
// ============================================================

TEST_F(ProtocolTest, Chat_PublicMessageRoundTrip) {
    ChatMessage sent{.type = ChatMessageType::PUBLIC,
                     .sender_name = "Pandamos",
                     .target_name = "",
                     .message = "Hola, gente!"};

    client_proto->send_chat_message(sent);
    EXPECT_EQ(server_proto->receive_command_type(), CommandType::CHAT);

    ChatMessage received = server_proto->receive_chat_message();
    EXPECT_EQ(received.type, ChatMessageType::PUBLIC);
    EXPECT_EQ(received.sender_name, sent.sender_name);
    EXPECT_EQ(received.target_name, "");
    EXPECT_EQ(received.message, sent.message);
}

TEST_F(ProtocolTest, Chat_PrivateMessageRoundTrip) {
    ChatMessage sent{.type = ChatMessageType::PRIVATE,
                     .sender_name = "Pandamos",
                     .target_name = "dipa",
                     .message = "vamos a las mazmorras?"};

    client_proto->send_chat_message(sent);
    server_proto->receive_command_type();

    ChatMessage received = server_proto->receive_chat_message();
    EXPECT_EQ(received.type, ChatMessageType::PRIVATE);
    EXPECT_EQ(received.target_name, "dipa");
    EXPECT_EQ(received.message, sent.message);
}

TEST_F(ProtocolTest, Chat_NpcCommandRoundTrip) {
    ChatMessage sent{.type = ChatMessageType::NPC_COMMAND,
                     .sender_name = "FarmerJohn",
                     .target_name = "Pierre",
                     .message = "/comprar semilla_frutilla 3"};

    client_proto->send_chat_message(sent);
    server_proto->receive_command_type();

    ChatMessage received = server_proto->receive_chat_message();
    EXPECT_EQ(received.type, ChatMessageType::NPC_COMMAND);
    EXPECT_EQ(received.message, sent.message);
}

TEST_F(ProtocolTest, Chat_EmptyMessageRoundTrip) {
    ChatMessage sent{.type = ChatMessageType::PUBLIC,
                     .sender_name = "dipa",
                     .target_name = "",
                     .message = ""};

    client_proto->send_chat_message(sent);
    server_proto->receive_command_type();

    ChatMessage received = server_proto->receive_chat_message();
    EXPECT_EQ(received.message, "");
}

// ============================================================
// END DAY OK
// ============================================================

TEST_F(ProtocolTest, EndDayOk_SendsCorrectOpcode) {
    client_proto->send_end_day_ok();
    EXPECT_EQ(server_proto->receive_command_type(), CommandType::END_DAY_OK);
}

// ============================================================
// LISTADOS
// ============================================================

TEST_F(ProtocolTest, ListWorlds_RoundTrip) {
    client_proto->send_list_worlds();
    EXPECT_EQ(server_proto->receive_command_type(), CommandType::LIST_WORLDS);

    WorldList sent;
    sent.worlds.push_back(WorldInfo{"default", "Standard Farm"});
    sent.worlds.push_back(WorldInfo{"forest", "Forest Farm"});

    server_proto->send_world_list(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::WORLD_LIST);

    WorldList received = client_proto->receive_world_list();
    ASSERT_EQ(received.worlds.size(), sent.worlds.size());
    EXPECT_EQ(received.worlds[0].map_id, sent.worlds[0].map_id);
    EXPECT_EQ(received.worlds[0].display_name, sent.worlds[0].display_name);
    EXPECT_EQ(received.worlds[1].map_id, sent.worlds[1].map_id);
    EXPECT_EQ(received.worlds[1].display_name, sent.worlds[1].display_name);
}

TEST_F(ProtocolTest, ListGames_RoundTrip) {
    client_proto->send_list_games("my_username");
    EXPECT_EQ(server_proto->receive_command_type(), CommandType::LIST_GAMES);
    ListGames lg = server_proto->receive_list_games();
    EXPECT_EQ(lg.username, "my_username");

    PlayerAppearance appearance{.hat = 1, .hair = 2, .shirt = 3, .pants = 4};
    GameList sent;
    sent.games.push_back(GameInfo{"Farm", "Owner", appearance, true, "Farmer"});

    server_proto->send_game_list(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::GAME_LIST);

    GameList received = client_proto->receive_game_list();
    ASSERT_EQ(received.games.size(), sent.games.size());
    EXPECT_EQ(received.games[0].game_name, sent.games[0].game_name);
    EXPECT_EQ(received.games[0].owner_name, sent.games[0].owner_name);
    expect_appearance_eq(received.games[0].owner_appearance, sent.games[0].owner_appearance);
    EXPECT_EQ(received.games[0].multiplayer, sent.games[0].multiplayer);
    EXPECT_EQ(received.games[0].player_name, sent.games[0].player_name);
}

// ============================================================
// CHEAT
// ============================================================

TEST_F(ProtocolTest, Cheat_SetHealthRoundTrip) {
    Cheat sent{.type = CheatType::SET_HEALTH, .value = 100};

    client_proto->send_cheat(sent);
    EXPECT_EQ(server_proto->receive_command_type(), CommandType::CHEAT);

    Cheat received = server_proto->receive_cheat();
    EXPECT_EQ(received.type, CheatType::SET_HEALTH);
    EXPECT_EQ(received.value, 100);
}

TEST_F(ProtocolTest, Cheat_AddGoldNegativeRoundTrip) {
    Cheat sent{.type = CheatType::ADD_GOLD, .value = -500};

    client_proto->send_cheat(sent);
    server_proto->receive_command_type();

    Cheat received = server_proto->receive_cheat();
    EXPECT_EQ(received.type, CheatType::ADD_GOLD);
    EXPECT_EQ(received.value, -500);
}

TEST_F(ProtocolTest, Cheat_CompleteBundleRoundTrip) {
    Cheat sent{.type = CheatType::COMPLETE_BUNDLE,
               .value = static_cast<int32_t>(BundleType::COMBAT)};

    client_proto->send_cheat(sent);
    server_proto->receive_command_type();

    Cheat received = server_proto->receive_cheat();
    EXPECT_EQ(received.type, CheatType::COMPLETE_BUNDLE);
    EXPECT_EQ(received.value, static_cast<int32_t>(BundleType::COMBAT));
}

TEST_F(ProtocolTest, Cheat_AdvanceDungeonLevelRoundTrip) {
    Cheat sent{.type = CheatType::ADVANCE_DUNGEON_LEVEL, .value = 3};

    client_proto->send_cheat(sent);
    server_proto->receive_command_type();

    Cheat received = server_proto->receive_cheat();
    EXPECT_EQ(received.type, CheatType::ADVANCE_DUNGEON_LEVEL);
    EXPECT_EQ(received.value, 3);
}

TEST_F(ProtocolTest, Cheat_NoParameterRoundTrip) {
    Cheat sent{.type = CheatType::COMPLETE_ALL_BUNDLES, .value = 0};

    client_proto->send_cheat(sent);
    server_proto->receive_command_type();

    Cheat received = server_proto->receive_cheat();
    EXPECT_EQ(received.type, CheatType::COMPLETE_ALL_BUNDLES);
    EXPECT_EQ(received.value, 0);
}

// ============================================================
// INVENTORY (servidor -> cliente)
// ============================================================

TEST_F(ProtocolTest, Inventory_FullRoundTrip) {
    Inventory sent{
            .player_id = 7,
            .equipped_slot = 3,
            .slots =
                    {
                            {.type = ItemType::COAL, .quantity = 50, .quality = 0},
                            {.type = ItemType::GOLD, .quantity = 1, .quality = 3},
                    },
    };

    server_proto->send_inventory(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::INVENTORY_UPDATE);

    Inventory received = client_proto->receive_inventory();
    EXPECT_EQ(received.player_id, 7);
    EXPECT_EQ(received.equipped_slot, 3);
    ASSERT_EQ(received.slots.size(), 2u);
    EXPECT_EQ(received.slots[0].type, ItemType::COAL);
    EXPECT_EQ(received.slots[0].quantity, 50);
    EXPECT_EQ(received.slots[0].quality, 0);
    EXPECT_EQ(received.slots[1].type, ItemType::GOLD);
    EXPECT_EQ(received.slots[1].quantity, 1);
    EXPECT_EQ(received.slots[1].quality, 3);
}

TEST_F(ProtocolTest, Inventory_EmptyRoundTrip) {
    Inventory sent{.player_id = 42, .equipped_slot = 5, .slots = {}};

    server_proto->send_inventory(sent);
    client_proto->receive_event_type();

    Inventory received = client_proto->receive_inventory();
    EXPECT_EQ(received.player_id, 42);
    EXPECT_EQ(received.equipped_slot, 5);
    EXPECT_TRUE(received.slots.empty());
}

// ============================================================
// CHEST CONTENTS (servidor -> cliente)
// ============================================================

TEST_F(ProtocolTest, ChestContents_FullRoundTrip) {
    ChestContents sent{
            .zone_id = 7,
            .tile_x = 12,
            .tile_y = 34,
            .slots =
                    {
                            {.type = ItemType::STRAWBERRY, .quantity = 25, .quality = 2},
                            {.type = ItemType::GOLD, .quantity = 3, .quality = 0},
                            {.type = ItemType::NONE, .quantity = 0, .quality = 0},
                    },
    };

    server_proto->send_chest_contents(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::CHEST_CONTENTS);

    ChestContents received = client_proto->receive_chest_contents();
    EXPECT_EQ(received.zone_id, sent.zone_id);
    EXPECT_EQ(received.tile_x, sent.tile_x);
    EXPECT_EQ(received.tile_y, sent.tile_y);
    ASSERT_EQ(received.slots.size(), sent.slots.size());

    for (std::size_t index = 0; index < sent.slots.size(); ++index) {
        EXPECT_EQ(received.slots[index].type, sent.slots[index].type);
        EXPECT_EQ(received.slots[index].quantity, sent.slots[index].quantity);
        EXPECT_EQ(received.slots[index].quality, sent.slots[index].quality);
    }
}

TEST_F(ProtocolTest, ChestContents_EmptyRoundTrip) {
    ChestContents sent{.zone_id = 3, .tile_x = 1, .tile_y = 2, .slots = {}};

    server_proto->send_chest_contents(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::CHEST_CONTENTS);

    ChestContents received = client_proto->receive_chest_contents();
    EXPECT_EQ(received.zone_id, 3u);
    EXPECT_EQ(received.tile_x, 1u);
    EXPECT_EQ(received.tile_y, 2u);
    EXPECT_TRUE(received.slots.empty());
}

// ============================================================
// GAME EVENTS (servidor -> cliente)
// ============================================================

TEST_F(ProtocolTest, GameEvents_MultipleEventsRoundTrip) {
    GameEvents sent{
            .tick = 12345,
            .events =
                    {
                            {.type = GameEventType::SOIL_TILLED,
                             .actor_id = 7,
                             .zone_id = 2,
                             .tile_x = 10,
                             .tile_y = 11},
                            {.type = GameEventType::ROCK_BROKEN,
                             .actor_id = 8,
                             .zone_id = 5,
                             .tile_x = 20,
                             .tile_y = 21},
                            {.type = GameEventType::ENEMY_KILLED,
                             .actor_id = 9,
                             .zone_id = 6,
                             .tile_x = 30,
                             .tile_y = 31},
                    },
    };

    server_proto->send_game_events(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::GAME_EVENTS);

    GameEvents received = client_proto->receive_game_events();
    EXPECT_EQ(received.tick, sent.tick);
    ASSERT_EQ(received.events.size(), sent.events.size());

    for (std::size_t index = 0; index < sent.events.size(); ++index) {
        expect_game_event_eq(received.events[index], sent.events[index]);
    }
}

TEST_F(ProtocolTest, GameEvents_EmptyRoundTrip) {
    GameEvents sent{.tick = 999, .events = {}};

    server_proto->send_game_events(sent);
    client_proto->receive_event_type();

    GameEvents received = client_proto->receive_game_events();
    EXPECT_EQ(received.tick, 999u);
    EXPECT_TRUE(received.events.empty());
}

TEST_F(ProtocolTest, GameEvents_ExtremeValuesRoundTrip) {
    GameEvents sent{
            .tick = std::numeric_limits<uint32_t>::max(),
            .events =
                    {
                            {.type = GameEventType::ROCK_HIT,
                             .actor_id = std::numeric_limits<uint32_t>::max(),
                             .zone_id = std::numeric_limits<uint16_t>::max(),
                             .tile_x = std::numeric_limits<uint16_t>::max(),
                             .tile_y = std::numeric_limits<uint16_t>::max()},
                    },
    };

    server_proto->send_game_events(sent);
    client_proto->receive_event_type();

    GameEvents received = client_proto->receive_game_events();
    EXPECT_EQ(received.tick, sent.tick);
    ASSERT_EQ(received.events.size(), 1u);
    expect_game_event_eq(received.events[0], sent.events[0]);
}

// ============================================================
// JOIN RESPONSE (servidor -> cliente)
// ============================================================

TEST_F(ProtocolTest, JoinResponse_SuccessRoundTrip) {
    JoinResponse sent{.status = JoinStatus::SUCCESS,
                      .assigned_player_id = 42,
                      .game_code = "XYZ789",
                      .map_name = "default"};

    server_proto->send_join_response(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::JOIN_RESPONSE);

    JoinResponse received = client_proto->receive_join_response();
    EXPECT_EQ(received.status, JoinStatus::SUCCESS);
    EXPECT_EQ(received.assigned_player_id, sent.assigned_player_id);
    EXPECT_EQ(received.game_code, sent.game_code);
    EXPECT_EQ(received.map_name, sent.map_name);
}

TEST_F(ProtocolTest, JoinResponse_GameNotFoundRoundTrip) {
    JoinResponse sent{.status = JoinStatus::GAME_NOT_FOUND,
                      .assigned_player_id = 0,
                      .game_code = "",
                      .map_name = ""};

    server_proto->send_join_response(sent);
    client_proto->receive_event_type();

    JoinResponse received = client_proto->receive_join_response();
    EXPECT_EQ(received.status, JoinStatus::GAME_NOT_FOUND);
}

TEST_F(ProtocolTest, JoinResponse_GameFullRoundTrip) {
    JoinResponse sent{.status = JoinStatus::GAME_FULL,
                      .assigned_player_id = 0,
                      .game_code = "",
                      .map_name = ""};

    server_proto->send_join_response(sent);
    client_proto->receive_event_type();

    JoinResponse received = client_proto->receive_join_response();
    EXPECT_EQ(received.status, JoinStatus::GAME_FULL);
}

// ============================================================
// CHAT BROADCAST (servidor -> cliente)
// ============================================================

TEST_F(ProtocolTest, ChatBroadcast_PublicMessageRoundTrip) {
    ChatMessage sent{.type = ChatMessageType::PUBLIC,
                     .sender_name = "MateCapo",
                     .target_name = "",
                     .message = "buenas noches!"};

    server_proto->send_chat_message(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::CHAT_BROADCAST);

    ChatMessage received = client_proto->receive_chat_message();
    EXPECT_EQ(received.sender_name, "MateCapo");
    EXPECT_EQ(received.message, "buenas noches!");
}

TEST_F(ProtocolTest, ChatBroadcast_SystemInfoRoundTrip) {
    ChatMessage sent{.type = ChatMessageType::SYSTEM_INFO,
                     .sender_name = "SERVER",
                     .target_name = "",
                     .message = "El dia ha terminado."};

    server_proto->send_chat_message(sent);
    client_proto->receive_event_type();

    ChatMessage received = client_proto->receive_chat_message();
    EXPECT_EQ(received.type, ChatMessageType::SYSTEM_INFO);
    EXPECT_EQ(received.message, sent.message);
}

// ============================================================
// DAY ENDED / GAME OVER
// ============================================================

TEST_F(ProtocolTest, DayEnded_SendsCorrectOpcode) {
    server_proto->send_day_ended();
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::DAY_ENDED);
}

TEST_F(ProtocolTest, GameOver_SendsCorrectOpcode) {
    server_proto->send_game_over();
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::GAME_OVER);
}

// ============================================================
// WORLD SNAPSHOT
// ============================================================

TEST_F(ProtocolTest, WorldSnapshot_MetadataRoundTrip) {
    WorldSnapshot sent{.current_tick = 500,
                       .game_time_minutes = 720,
                       .current_day = 2,
                       .is_day_ending = false};

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    EXPECT_EQ(received.current_tick, sent.current_tick);
    EXPECT_EQ(received.game_time_minutes, sent.game_time_minutes);
    EXPECT_EQ(received.current_day, sent.current_day);
    EXPECT_FALSE(received.is_day_ending);
}

TEST_F(ProtocolTest, WorldSnapshot_IsDayEndingRoundTrip) {
    WorldSnapshot sent{.current_tick = 1000,
                       .game_time_minutes = 1320,
                       .current_day = 5,
                       .is_day_ending = true};

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    EXPECT_TRUE(received.is_day_ending);
}


TEST_F(ProtocolTest, WorldSnapshot_PlayerWithCustomAppearanceRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};

    PlayerAppearance custom_app{
            .hat = 45,
            .hair = 5,
            .shirt = 7,
            .pants = 2,
    };
    sent.players.push_back(
            make_player(42, 10.5f, 20.0f, 100, 85, Direction::DOWN, 0, 1, 0, custom_app));

    server_proto->send_world_snapshot(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::WORLD_SNAPSHOT);

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.players.size(), 1u);
    expect_player_eq(received.players[0], sent.players[0]);
}

TEST_F(ProtocolTest, WorldSnapshot_SinglePlayerRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};
    // zone no-cero para ejercitar el htons/ntohs del wire.
    sent.players.push_back(make_player(42, 10.5f, 20.0f, 100, 85, Direction::DOWN, 0, 1, 7));

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.players.size(), 1u);
    expect_player_eq(received.players[0], sent.players[0]);
}

TEST_F(ProtocolTest, WorldSnapshot_PlayerFaintedRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};
    sent.players.push_back(make_player(42, 10.5f, 20.0f, 0, 85, Direction::DOWN, 0, 1, 0, {}, 1234,
                                       "pandamos", true));
    sent.players.push_back(
            make_player(43, 12.5f, 22.0f, 100, 85, Direction::UP, 0, 1, 0, {}, 500, "dipa", false));

    server_proto->send_world_snapshot(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::WORLD_SNAPSHOT);

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.players.size(), 2u);
    expect_player_eq(received.players[0], sent.players[0]);
    expect_player_eq(received.players[1], sent.players[1]);
}

TEST_F(ProtocolTest, WorldSnapshot_PlayerUsingToolRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};
    sent.players.push_back(make_player(42, 10.5f, 20.0f, 100, 85, Direction::DOWN,
                                       static_cast<uint8_t>(PlayerAction::USE_TOOL), 1, 0));

    server_proto->send_world_snapshot(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::WORLD_SNAPSHOT);

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.players.size(), 1u);
    EXPECT_EQ(received.players[0].current_action, static_cast<uint8_t>(PlayerAction::USE_TOOL));
}

TEST_F(ProtocolTest, WorldSnapshot_MultiplePlayersRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 10, .game_time_minutes = 400, .current_day = 1, .is_day_ending = false};

    for (uint32_t i = 0; i < 4; ++i) {
        sent.players.push_back(make_player(i + 1, static_cast<float>(i * 10),
                                           static_cast<float>(i * 5), 100, 100, Direction::UP, 0,
                                           0));
    }

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.players.size(), 4u);
    for (uint32_t i = 0; i < 4; ++i) {
        expect_player_eq(received.players[i], sent.players[i]);
    }
}

TEST_F(ProtocolTest, WorldSnapshot_PlayerNamesRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};

    // Largos distintos, uno vacio y uno con tilde (varios bytes por letra): si se
    // corriera un byte, el resto del snapshot llegaria mal.
    const std::vector<std::string> names = {"dipa", "", "José", "nombre_de_20_letras_"};
    for (uint32_t i = 0; i < names.size(); ++i) {
        PlayerSnapshot player = make_player(i + 1);
        player.name = names[i];
        sent.players.push_back(player);
    }

    server_proto->send_world_snapshot(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::WORLD_SNAPSHOT);

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.players.size(), names.size());
    for (std::size_t i = 0; i < names.size(); ++i) {
        EXPECT_EQ(received.players[i].name, names[i]);
        expect_player_eq(received.players[i], sent.players[i]);
    }
}

TEST_F(ProtocolTest, WorldSnapshot_EnemyRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};
    sent.enemies.push_back(make_enemy(99, EnemyType::MALE_VAMPIRE, 50.0f, 75.0f, 60,
                                      Direction::LEFT, EnemyAction::ATTACK, EnemyState::RAGE));

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.enemies.size(), 1u);
    EXPECT_EQ(received.enemies[0].enemy_id, 99u);
    EXPECT_EQ(received.enemies[0].zone_id, 4u);
    EXPECT_EQ(received.enemies[0].type, EnemyType::MALE_VAMPIRE);
    EXPECT_FLOAT_EQ(received.enemies[0].pos_x, 50.0f);
    EXPECT_EQ(received.enemies[0].health_percent, 60u);
    EXPECT_EQ(received.enemies[0].direction, Direction::LEFT);
    EXPECT_EQ(received.enemies[0].action, EnemyAction::ATTACK);
    EXPECT_EQ(received.enemies[0].state, EnemyState::RAGE);
}

TEST_F(ProtocolTest, WorldSnapshot_ProjectileRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};
    sent.projectiles.push_back(ProjectileSnapshot{.projectile_id = 7,
                                                  .zone_id = 5,
                                                  .type = ProjectileType::GREEN_FLAME,
                                                  .pos_x = 12.5f,
                                                  .pos_y = 3.25f});

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.projectiles.size(), 1u);
    EXPECT_EQ(received.projectiles[0].projectile_id, 7u);
    EXPECT_EQ(received.projectiles[0].zone_id, 5u);
    EXPECT_EQ(received.projectiles[0].type, ProjectileType::GREEN_FLAME);
    EXPECT_FLOAT_EQ(received.projectiles[0].pos_x, 12.5f);
    EXPECT_FLOAT_EQ(received.projectiles[0].pos_y, 3.25f);
}

TEST_F(ProtocolTest, WorldSnapshot_TileCropRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};
    sent.modified_tiles.push_back(make_tile(3, 7, CropType::STRAWBERRY, 50, true, true));

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.modified_tiles.size(), 1u);
    EXPECT_EQ(received.modified_tiles[0].tile_x, 3u);
    EXPECT_EQ(received.modified_tiles[0].tile_y, 7u);
    EXPECT_EQ(received.modified_tiles[0].crop_type, CropType::STRAWBERRY);
    EXPECT_EQ(received.modified_tiles[0].growth_percent, 50u);
    EXPECT_TRUE(received.modified_tiles[0].is_tilled);
    EXPECT_TRUE(received.modified_tiles[0].is_watered);
    EXPECT_TRUE(received.modified_tiles[0].needs_water);
}

TEST_F(ProtocolTest, WorldSnapshot_DroppedItemRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};
    sent.dropped_items.push_back(make_dropped_item(200, ItemType::GOLD, 15.0f, 30.0f));

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.dropped_items.size(), 1u);
    EXPECT_EQ(received.dropped_items[0].entity_id, 200u);
    EXPECT_EQ(received.dropped_items[0].item_type, ItemType::GOLD);
    EXPECT_FLOAT_EQ(received.dropped_items[0].pos_x, 15.0f);
}

TEST_F(ProtocolTest, WorldSnapshot_EmptyVectorsRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    EXPECT_EQ(received.players.size(), 0u);
    EXPECT_EQ(received.enemies.size(), 0u);
    EXPECT_EQ(received.modified_tiles.size(), 0u);
    EXPECT_EQ(received.dropped_items.size(), 0u);
    EXPECT_EQ(received.objects.size(), 0u);
    EXPECT_EQ(received.projectiles.size(), 0u);
    EXPECT_EQ(received.minerals.size(), 0u);
    EXPECT_EQ(received.traps.size(), 0u);
}

TEST_F(ProtocolTest, WorldSnapshot_MineralRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};

    sent.minerals.push_back(MineralSnapshot{
            .rock_id = 101,
            .zone_id = 7,
            .mineral_type = ItemType::SILVER,
            .pos_x = 12.0f,
            .pos_y = 18.0f,
            .hits_remaining = 3,
    });
    sent.minerals.push_back(MineralSnapshot{
            .rock_id = 102,
            .zone_id = 7,
            .mineral_type = ItemType::GOLD,
            .pos_x = 15.0f,
            .pos_y = 20.0f,
            .hits_remaining = 4,
    });

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.minerals.size(), 2u);

    EXPECT_EQ(received.minerals[0].rock_id, 101u);
    EXPECT_EQ(received.minerals[0].zone_id, 7u);
    EXPECT_EQ(received.minerals[0].mineral_type, ItemType::SILVER);
    EXPECT_FLOAT_EQ(received.minerals[0].pos_x, 12.0f);
    EXPECT_FLOAT_EQ(received.minerals[0].pos_y, 18.0f);
    EXPECT_EQ(received.minerals[0].hits_remaining, 3u);

    EXPECT_EQ(received.minerals[1].rock_id, 102u);
    EXPECT_EQ(received.minerals[1].zone_id, 7u);
    EXPECT_EQ(received.minerals[1].mineral_type, ItemType::GOLD);
    EXPECT_FLOAT_EQ(received.minerals[1].pos_x, 15.0f);
    EXPECT_FLOAT_EQ(received.minerals[1].pos_y, 20.0f);
    EXPECT_EQ(received.minerals[1].hits_remaining, 4u);
}

TEST_F(ProtocolTest, WorldSnapshot_TrapRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};

    sent.traps.push_back(TrapSnapshot{
            .trap_id = 70001,
            .zone_id = 6,
            .type = TrapType::SPIKES,
            .pos_x = 11.0f,
            .pos_y = 7.0f,
            .facing = Direction::NONE,
            .active = false,
            .phase_left_ms = 1250,
            .phase_total_ms = 5000,
    });
    sent.traps.push_back(TrapSnapshot{
            .trap_id = 2,
            .zone_id = 8,
            .type = TrapType::FLAMETHROWER,
            .pos_x = 14.0f,
            .pos_y = 3.0f,
            .facing = Direction::RIGHT,
            .active = true,
            .phase_left_ms = 400,
            .phase_total_ms = 1500,
    });

    server_proto->send_world_snapshot(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::WORLD_SNAPSHOT);

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.traps.size(), 2u);

    EXPECT_EQ(received.traps[0].trap_id, 70001u);
    EXPECT_EQ(received.traps[0].zone_id, 6u);
    EXPECT_FLOAT_EQ(received.traps[0].pos_x, 11.0f);
    EXPECT_FLOAT_EQ(received.traps[0].pos_y, 7.0f);
    EXPECT_EQ(received.traps[0].type, TrapType::SPIKES);
    EXPECT_EQ(received.traps[0].facing, Direction::NONE);
    EXPECT_FALSE(received.traps[0].active);
    EXPECT_EQ(received.traps[0].phase_left_ms, 1250u);
    EXPECT_EQ(received.traps[0].phase_total_ms, 5000u);

    EXPECT_EQ(received.traps[1].trap_id, 2u);
    EXPECT_EQ(received.traps[1].zone_id, 8u);
    EXPECT_FLOAT_EQ(received.traps[1].pos_x, 14.0f);
    EXPECT_FLOAT_EQ(received.traps[1].pos_y, 3.0f);
    EXPECT_EQ(received.traps[1].type, TrapType::FLAMETHROWER);
    EXPECT_EQ(received.traps[1].facing, Direction::RIGHT);
    EXPECT_TRUE(received.traps[1].active);
    EXPECT_EQ(received.traps[1].phase_left_ms, 400u);
    EXPECT_EQ(received.traps[1].phase_total_ms, 1500u);
}

TEST_F(ProtocolTest, WorldSnapshot_WorldObjectRoundTrip) {
    WorldSnapshot sent{
            .current_tick = 1, .game_time_minutes = 360, .current_day = 1, .is_day_ending = false};

    sent.objects.push_back(WorldObjectSnapshot{
            .object_id = 42,
            .zone_id = 9,
            .type = ObjectType::CHEST,
            .item_type = ItemType::CHEST,
            .pos_x = 3.5f,
            .pos_y = 2.5f,
    });
    sent.objects.push_back(WorldObjectSnapshot{
            .object_id = 43,
            .zone_id = 9,
            .type = ObjectType::FURNITURE,
            .item_type = ItemType::FURNITURE_TABLE,
            .pos_x = 7.5f,
            .pos_y = 4.5f,
    });

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.objects.size(), 2u);
    EXPECT_EQ(received.objects[0].object_id, 42u);
    EXPECT_EQ(received.objects[0].zone_id, 9u);
    EXPECT_EQ(received.objects[0].type, ObjectType::CHEST);
    EXPECT_EQ(received.objects[0].item_type, ItemType::CHEST);
    EXPECT_FLOAT_EQ(received.objects[0].pos_x, 3.5f);
    EXPECT_FLOAT_EQ(received.objects[0].pos_y, 2.5f);

    EXPECT_EQ(received.objects[1].object_id, 43u);
    EXPECT_EQ(received.objects[1].type, ObjectType::FURNITURE);
    EXPECT_EQ(received.objects[1].item_type, ItemType::FURNITURE_TABLE);
    EXPECT_FLOAT_EQ(received.objects[1].pos_x, 7.5f);
    EXPECT_FLOAT_EQ(received.objects[1].pos_y, 4.5f);
}

// ============================================================
// ADVANCED PROTOCOL CASES (Stream / UTF8)
// ============================================================

TEST_F(ProtocolTest, TCPStream_MultipleCommandsBackToBack) {
    MoveInput move_sent{.dir_x = 1.0f, .dir_y = 0.0f};
    ChatMessage chat_sent{.type = ChatMessageType::PUBLIC,
                          .sender_name = "John",
                          .target_name = "",
                          .message = "Hi"};
    Action action_sent{.type = ActionType::INTERACT,
                       .target_x = 0.0f,
                       .target_y = 0.0f,
                       .target_entity_id = 1,
                       .item_slot = 0};

    client_proto->send_move_input(move_sent);
    client_proto->send_chat_message(chat_sent);
    client_proto->send_action(action_sent);

    EXPECT_EQ(server_proto->receive_command_type(), CommandType::MOVE_INPUT);
    MoveInput move_recv = server_proto->receive_move_input();
    EXPECT_FLOAT_EQ(move_recv.dir_x, 1.0f);

    EXPECT_EQ(server_proto->receive_command_type(), CommandType::CHAT);
    ChatMessage chat_recv = server_proto->receive_chat_message();
    EXPECT_EQ(chat_recv.message, "Hi");

    EXPECT_EQ(server_proto->receive_command_type(), CommandType::ACTION);
    Action action_recv = server_proto->receive_action();
    EXPECT_EQ(action_recv.target_entity_id, 1u);
}

TEST_F(ProtocolTest, WorldSnapshot_FullCompositeRoundTrip) {
    WorldSnapshot sent{.current_tick = 100,
                       .game_time_minutes = 720,
                       .current_day = 3,
                       .is_day_ending = false};
    sent.players.push_back(make_player(1, 10.0f, 10.0f));
    sent.enemies.push_back(make_enemy(5, EnemyType::ORC, 20.0f, 20.0f, 80));
    sent.modified_tiles.push_back(make_tile(2, 2, CropType::PUMPKIN, 100, true, false, false));
    sent.dropped_items.push_back(make_dropped_item(10, ItemType::COAL, 15.0f, 15.0f));

    server_proto->send_world_snapshot(sent);
    client_proto->receive_event_type();

    WorldSnapshot received = client_proto->receive_world_snapshot();
    ASSERT_EQ(received.players.size(), 1u);
    ASSERT_EQ(received.enemies.size(), 1u);
    ASSERT_EQ(received.modified_tiles.size(), 1u);
    ASSERT_EQ(received.dropped_items.size(), 1u);

    expect_player_eq(received.players[0], sent.players[0]);
    EXPECT_EQ(received.enemies[0].type, EnemyType::ORC);
    EXPECT_EQ(received.modified_tiles[0].crop_type, CropType::PUMPKIN);
}

TEST_F(ProtocolTest, Chat_UTF8AndSpecialCharactersRoundTrip) {
    ChatMessage sent{.type = ChatMessageType::PUBLIC,
                     .sender_name = "Ramón",
                     .target_name = "",
                     .message = "¡Hola! ¿Vamos a la mazmorra de día? #1"};

    client_proto->send_chat_message(sent);
    server_proto->receive_command_type();

    ChatMessage received = server_proto->receive_chat_message();
    EXPECT_EQ(received.sender_name, "Ramón");
    EXPECT_EQ(received.message, "¡Hola! ¿Vamos a la mazmorra de día? #1");
}


TEST_F(ProtocolTest, EnableMultiplayer_CommandTypeRoundTrip) {
    client_proto->send_enable_multiplayer();
    EXPECT_EQ(server_proto->receive_command_type(), CommandType::ENABLE_MULTIPLAYER);

    EnableMultiplayer received = server_proto->receive_enable_multiplayer();
    (void)received;
}

TEST_F(ProtocolTest, MultiplayerStatus_AllFieldsRoundTrip) {
    MultiplayerStatus sent{.status = JoinStatus::SUCCESS, .invite_code = "ABC123XYZ"};

    server_proto->send_multiplayer_status(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::MULTIPLAYER_STATUS);

    MultiplayerStatus received = client_proto->receive_multiplayer_status();
    EXPECT_EQ(received.status, sent.status);
    EXPECT_EQ(received.invite_code, sent.invite_code);
}

// ============================================================
// COMMUNITY CENTER STATUS (servidor -> cliente)
// ============================================================

TEST_F(ProtocolTest, CommunityCenterStatus_EmptyRoundTrip) {
    CommunityCenterStatus sent{.is_completed = false, .bundles = {}};

    server_proto->send_community_center_status(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::COMMUNITY_CENTER_STATUS);

    CommunityCenterStatus received = client_proto->receive_community_center_status();
    EXPECT_FALSE(received.is_completed);
    EXPECT_TRUE(received.bundles.empty());
}

TEST_F(ProtocolTest, CommunityCenterStatus_FullRoundTrip) {
    BundleItemStatus strawberry_item{
            .item_type = ItemType::STRAWBERRY,
            .minimum_quality = Quality::GOOD,
            .required_quantity = 5,
            .donated_quantity = 2,
            .remaining_quantity = 3,
    };
    BundleItemStatus egg_item{
            .item_type = ItemType::EGG,
            .minimum_quality = Quality::BASE,
            .required_quantity = 10,
            .donated_quantity = 10,
            .remaining_quantity = 0,
    };

    BundleStatus crops_bundle{
            .type = BundleType::CROPS,
            .is_completed = false,
            .items = {strawberry_item, egg_item},
            .required_gold = 0,
            .donated_gold = 0,
            .remaining_gold = 0,
            .combat_requirements = {},
    };

    BundleStatus money_bundle{
            .type = BundleType::MONEY,
            .is_completed = true,
            .items = {},
            .required_gold = 2500,
            .donated_gold = 2500,
            .remaining_gold = 0,
            .combat_requirements = {},
    };

    CombatRequirementStatus skeleton_combat{
            .enemy_type = EnemyType::SKELETON,
            .is_completed = true,
    };
    CombatRequirementStatus vampire_combat{
            .enemy_type = EnemyType::MALE_VAMPIRE,
            .is_completed = false,
    };

    BundleStatus combat_bundle{
            .type = BundleType::COMBAT,
            .is_completed = false,
            .items = {},
            .required_gold = 0,
            .donated_gold = 0,
            .remaining_gold = 0,
            .combat_requirements = {skeleton_combat, vampire_combat},
    };

    CommunityCenterStatus sent{
            .is_completed = false,
            .bundles = {crops_bundle, money_bundle, combat_bundle},
    };

    server_proto->send_community_center_status(sent);
    EXPECT_EQ(client_proto->receive_event_type(), ServerEventType::COMMUNITY_CENTER_STATUS);

    CommunityCenterStatus received = client_proto->receive_community_center_status();
    EXPECT_FALSE(received.is_completed);
    ASSERT_EQ(received.bundles.size(), 3u);

    EXPECT_EQ(received.bundles[0].type, BundleType::CROPS);
    EXPECT_FALSE(received.bundles[0].is_completed);
    ASSERT_EQ(received.bundles[0].items.size(), 2u);
    EXPECT_EQ(received.bundles[0].items[0].item_type, ItemType::STRAWBERRY);
    EXPECT_EQ(received.bundles[0].items[0].minimum_quality, Quality::GOOD);
    EXPECT_EQ(received.bundles[0].items[0].required_quantity, 5u);
    EXPECT_EQ(received.bundles[0].items[0].donated_quantity, 2u);
    EXPECT_EQ(received.bundles[0].items[0].remaining_quantity, 3u);
    EXPECT_EQ(received.bundles[0].items[1].item_type, ItemType::EGG);
    EXPECT_EQ(received.bundles[0].items[1].minimum_quality, Quality::BASE);
    EXPECT_EQ(received.bundles[0].items[1].required_quantity, 10u);
    EXPECT_EQ(received.bundles[0].items[1].donated_quantity, 10u);
    EXPECT_EQ(received.bundles[0].items[1].remaining_quantity, 0u);

    EXPECT_EQ(received.bundles[1].type, BundleType::MONEY);
    EXPECT_TRUE(received.bundles[1].is_completed);
    EXPECT_EQ(received.bundles[1].required_gold, 2500u);
    EXPECT_EQ(received.bundles[1].donated_gold, 2500u);
    EXPECT_EQ(received.bundles[1].remaining_gold, 0u);

    EXPECT_EQ(received.bundles[2].type, BundleType::COMBAT);
    EXPECT_FALSE(received.bundles[2].is_completed);
    ASSERT_EQ(received.bundles[2].combat_requirements.size(), 2u);
    EXPECT_EQ(received.bundles[2].combat_requirements[0].enemy_type, EnemyType::SKELETON);
    EXPECT_TRUE(received.bundles[2].combat_requirements[0].is_completed);
    EXPECT_EQ(received.bundles[2].combat_requirements[1].enemy_type, EnemyType::MALE_VAMPIRE);
    EXPECT_FALSE(received.bundles[2].combat_requirements[1].is_completed);
}

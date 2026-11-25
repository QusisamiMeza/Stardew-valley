#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "game/farm/quality.h"
#include "game/social/chat_manager.h"
#include "game/town/community_center_command.h"
#include "game/world.h"
#include "map/map_parser.h"

#include "default_map_zones.h"

namespace {

// Delegate minimo para capturar los SYSTEM_INFO que llegan via deliver_chat.
class CapturingDelegate: public GameLoopDelegate {
public:
    std::vector<ChatMessage> delivered;

    void broadcast(const WorldSnapshot&) override {}
    void broadcast_events(const GameEvents&) override {}
    void respond_join(uint32_t, JoinStatus, const std::string&, const std::string&) override {}
    void send_inventory(uint32_t, const Inventory&) override {}
    void send_chest_contents(uint32_t, const ChestContents&) override {}
    void deliver_chat(uint32_t, const ChatMessage& message) override {
        delivered.push_back(message);
    }
    void broadcast_chat(const ChatMessage&) override {}
    void broadcast_community_center_status(const CommunityCenterStatus&) override {}
    void send_community_center_status(uint32_t, const CommunityCenterStatus&) override {}
    bool enable_multiplayer(uint32_t) override { return false; }
    std::size_t connected_client_count() override { return 1; }
    void on_tick() override {}
};

}  // namespace

#ifndef TEST_MAPS_DIR
#define TEST_MAPS_DIR "tests/maps"
#endif

class DonationCommandTest: public ::testing::Test {
protected:
    // Vive mas que cada World del test: World guarda una referencia.
    GameEventLog event_log;
    MapParser parser;

    Map load_default_map() { return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"); }

    World make_world() {
        World world(load_default_map(), event_log);
        world.add_player(1, "donante");
        return world;
    }
};

TEST_F(DonationCommandTest, RejectsDonationOutsideCommunityCenter) {
    World world = make_world();
    CommunityCenterCommand command(world);

    // El jugador spawnea en la granja
    const std::string result = command.execute(1, "metales carbon 1");
    EXPECT_NE(result.find("centro comunitario"), std::string::npos);
}

TEST_F(DonationCommandTest, RejectsInvalidBundleOrItem) {
    World world = make_world();
    world.player(1)->set_zone_id(default_map::ZONE_COMMUNITY_CENTER);
    CommunityCenterCommand command(world);

    const std::string invalid_bundle = command.execute(1, "inexistente carbon 1");
    EXPECT_NE(invalid_bundle.find("Bundle no reconocido"), std::string::npos);

    const std::string invalid_item = command.execute(1, "metales piedra 1");
    EXPECT_NE(invalid_item.find("Item no reconocido"), std::string::npos);
}

TEST_F(DonationCommandTest, DonatesGoldWhenInCommunityCenter) {
    World world = make_world();
    world.player(1)->set_zone_id(default_map::ZONE_COMMUNITY_CENTER);
    world.player(1)->add_gold(1000);
    const uint32_t gold_before = world.player(1)->get_gold();

    CommunityCenterCommand command(world);
    const std::string result = command.execute(1, "dinero 500");

    EXPECT_NE(result.find("Donaste 500 de oro"), std::string::npos);
    EXPECT_EQ(world.player(1)->get_gold(), gold_before - 500);
}

TEST_F(DonationCommandTest, ClampsGoldDonationToRemainingAndKeepsExcess) {
    World world = make_world();
    world.player(1)->set_zone_id(default_map::ZONE_COMMUNITY_CENTER);
    world.player(1)->remove_gold(world.player(1)->get_gold());
    world.player(1)->add_gold(10000);

    CommunityCenterCommand command(world);
    ASSERT_NE(command.execute(1, "dinero 9800").find("Donaste 9800"), std::string::npos);
    world.player(1)->add_gold(800);

    const std::string result = command.execute(1, "dinero 500");

    EXPECT_NE(result.find("Donaste 200 de oro"), std::string::npos);
    EXPECT_EQ(world.player(1)->get_gold(), 800u);
}

TEST_F(DonationCommandTest, RejectsGoldDonationIfInsufficientFunds) {
    World world = make_world();
    world.player(1)->set_zone_id(default_map::ZONE_COMMUNITY_CENTER);
    world.player(1)->remove_gold(world.player(1)->get_gold());

    CommunityCenterCommand command(world);
    const std::string result = command.execute(1, "dinero 100");

    EXPECT_NE(result.find("No pudiste donar"), std::string::npos);
}

TEST_F(DonationCommandTest, DonatesMetalsWhenHoldingRequiredItems) {
    World world = make_world();
    world.player(1)->set_zone_id(default_map::ZONE_COMMUNITY_CENTER);
    world.player(1)->add_item(ItemType::COAL, 5);

    CommunityCenterCommand command(world);
    const std::string result = command.execute(1, "metales carbon 3");

    EXPECT_NE(result.find("con exito"), std::string::npos);
    EXPECT_EQ(world.player(1)->count_item(ItemType::COAL), 2u);
}

TEST_F(DonationCommandTest, ClampsItemDonationToRemainingAndKeepsExcess) {
    World world = make_world();
    world.player(1)->set_zone_id(default_map::ZONE_COMMUNITY_CENTER);
    world.player(1)->add_item(ItemType::COAL, 15);

    CommunityCenterCommand command(world);
    const std::string result = command.execute(1, "metales carbon 15");

    EXPECT_NE(result.find("Donaste 10 unidades"), std::string::npos);
    EXPECT_EQ(world.player(1)->count_item(ItemType::COAL), 5u);
}

TEST_F(DonationCommandTest, RejectsCropsWithInsufficientQuality) {
    World world = make_world();
    world.player(1)->set_zone_id(default_map::ZONE_COMMUNITY_CENTER);
    // Frutilla con calidad base (0)
    world.player(1)->add_item(ItemType::STRAWBERRY, 3, static_cast<uint8_t>(Quality::BASE));

    CommunityCenterCommand command(world);
    // El bundle de cultivos pide calidad increíble (3)
    const std::string result = command.execute(1, "cultivos frutilla 1");

    EXPECT_NE(result.find("calidad requerida"), std::string::npos);
    EXPECT_EQ(world.player(1)->count_item(ItemType::STRAWBERRY), 3u);
}

TEST_F(DonationCommandTest, AcceptsCropsWithIncredibleQuality) {
    World world = make_world();
    world.player(1)->set_zone_id(default_map::ZONE_COMMUNITY_CENTER);
    // Frutilla con calidad increíble (AMAZING = 3)
    world.player(1)->add_item(ItemType::STRAWBERRY, 3, static_cast<uint8_t>(Quality::AMAZING));

    CommunityCenterCommand command(world);
    const std::string result = command.execute(1, "cultivos frutilla 2");

    EXPECT_NE(result.find("con exito"), std::string::npos);
    EXPECT_EQ(world.player(1)->count_item(ItemType::STRAWBERRY), 1u);
}

// --- Regresion: /donar via ChatManager como NPC_COMMAND ---
//
// Antes del fix, /donar llegaba como NPC_COMMAND, el handler llamaba a
// resolve_merchant y, si no habia comerciante cerca, respondia "No hay ningun
// comerciante cerca." sin ejecutar la donacion.
// Este test verifica que el ChatManager lo intercepta antes de buscar un
// comerciante, independientemente del tipo de mensaje.

class DonationRoutingTest: public ::testing::Test {
protected:
    GameEventLog event_log;
    MapParser parser;
    CapturingDelegate delegate;

    Map load_map() { return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml"); }
};

TEST_F(DonationRoutingTest, DonarOutsideCommunityCenter_ReturnsZoneError) {
    World world(load_map(), event_log);
    world.add_player(1, "donante");
    // El jugador spawnea en la granja, no en el centro comunitario.

    ChatManager chat(world, delegate);
    chat.handle(1, ChatMessage{ChatMessageType::NPC_COMMAND, "", "", "/donar dinero 100"});

    ASSERT_FALSE(delegate.delivered.empty());
    const ChatMessage& reply = delegate.delivered.back();
    EXPECT_EQ(reply.type, ChatMessageType::SYSTEM_INFO);
    EXPECT_NE(reply.message.find("centro comunitario"), std::string::npos);
}

TEST_F(DonationRoutingTest, DonarAsNpcCommandDoesNotRequireMerchantNearby) {
    World world(load_map(), event_log);
    world.add_player(1, "donante");
    world.player(1)->set_zone_id(default_map::ZONE_COMMUNITY_CENTER);
    world.player(1)->add_gold(500);
    const uint32_t gold_before = world.player(1)->get_gold();

    ChatManager chat(world, delegate);
    // El cliente real siempre manda /donar como NPC_COMMAND.
    // No hay ningun comerciante en el mapa cerca del jugador.
    chat.handle(1, ChatMessage{ChatMessageType::NPC_COMMAND, "", "", "/donar dinero 100"});

    ASSERT_FALSE(delegate.delivered.empty());
    const ChatMessage& reply = delegate.delivered.back();
    EXPECT_EQ(reply.type, ChatMessageType::SYSTEM_INFO);
    EXPECT_NE(reply.message.find("Donaste 100"), std::string::npos);
    EXPECT_EQ(world.player(1)->get_gold(), gold_before - 100);
}

TEST_F(DonationRoutingTest, DonarAsPublicAlsoWorks) {
    World world(load_map(), event_log);
    world.add_player(1, "donante");
    world.player(1)->set_zone_id(default_map::ZONE_COMMUNITY_CENTER);
    world.player(1)->add_gold(200);
    const uint32_t gold_before = world.player(1)->get_gold();

    ChatManager chat(world, delegate);
    chat.handle(1, ChatMessage{ChatMessageType::PUBLIC, "", "", "/donar dinero 50"});

    ASSERT_FALSE(delegate.delivered.empty());
    const ChatMessage& reply = delegate.delivered.back();
    EXPECT_EQ(reply.type, ChatMessageType::SYSTEM_INFO);
    EXPECT_NE(reply.message.find("Donaste 50"), std::string::npos);
    EXPECT_EQ(world.player(1)->get_gold(), gold_before - 50);
}

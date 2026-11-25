#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "game/social/gift_manager.h"
#include "game/world.h"
#include "map/map_parser.h"

namespace {

class FakeDelegate: public GameLoopDelegate {
public:
    std::vector<ChatMessage> delivered;
    std::vector<uint32_t> delivered_recipients;
    std::vector<uint32_t> inventory_updates;

    void clear() {
        delivered.clear();
        delivered_recipients.clear();
        inventory_updates.clear();
    }

    void broadcast(const WorldSnapshot&) override {}
    void broadcast_events(const GameEvents&) override {}
    void respond_join(uint32_t, JoinStatus, const std::string&, const std::string&) override {}
    void send_inventory(uint32_t client_id, const Inventory&) override {
        inventory_updates.push_back(client_id);
    }
    void deliver_chat(uint32_t client_id, const ChatMessage& message) override {
        delivered.push_back(message);
        delivered_recipients.push_back(client_id);
    }
    void broadcast_chat(const ChatMessage&) override {}
    void broadcast_community_center_status(const CommunityCenterStatus&) override {}
    void send_community_center_status(uint32_t, const CommunityCenterStatus&) override {}
    bool enable_multiplayer(uint32_t) override { return false; }
    std::size_t connected_client_count() override { return 1; }
    void on_tick() override {}
    void send_chest_contents(uint32_t, const ChestContents&) override {}
};

Map load_test_map() {
    MapParser parser;
    return parser.load(std::string(TEST_MAPS_DIR) + "/default.toml");
}

}  // namespace

TEST(GiftTest, ProposeGiftSuccess) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    // Alice equipa una papa en slot 8 (slots 0..3 son herramientas, 4..7 semillas)
    world.player(1)->add_item(ItemType::POTATO, 3, 1);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);

    ASSERT_EQ(delegate.delivered.size(), 2u);
    EXPECT_EQ(delegate.delivered_recipients[0], 1u);
    EXPECT_NE(delegate.delivered[0].message.find("Le ofreciste un regalo a bob"),
              std::string::npos);

    EXPECT_EQ(delegate.delivered_recipients[1], 2u);
    EXPECT_NE(delegate.delivered[1].message.find("alice quiere darte un regalo"),
              std::string::npos);
    EXPECT_NE(delegate.delivered[1].message.find("/accept"), std::string::npos);
}

TEST(GiftTest, ProposeGiftRejectsToolsAndEmptyHand) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    // Slot 0 es PICKAXE (herramienta inicial)
    world.player(1)->select_slot(0);
    gifts.make_gift(1, 2);

    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_EQ(delegate.delivered_recipients[0], 1u);
    EXPECT_NE(delegate.delivered[0].message.find("No podes regalar herramientas"),
              std::string::npos);

    // Slot 8 esta vacio
    delegate.clear();
    world.player(1)->select_slot(8);
    gifts.make_gift(1, 2);

    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_EQ(delegate.delivered_recipients[0], 1u);
    EXPECT_NE(delegate.delivered[0].message.find("No podes regalar herramientas"),
              std::string::npos);
}

TEST(GiftTest, ProposeGiftRejectsSelfAndOutOfReach) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->add_item(ItemType::POTATO, 1, 0);
    world.player(1)->select_slot(8);

    // Auto-regalo
    gifts.make_gift(1, 1);
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find("No podes hacerte un regalo a vos mismo"),
              std::string::npos);

    // Fuera de alcance
    delegate.clear();
    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(1.0f, 1.0f));
    world.player(2)->set_position(Position(10.0f, 10.0f));

    gifts.make_gift(1, 2);
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find("Estas demasiado lejos"), std::string::npos);
}

TEST(GiftTest, ProposeGiftRejectsWhenAlreadyPending) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));
    ASSERT_TRUE(world.add_player(3, "charlie"));

    for (uint32_t id = 1; id <= 3; ++id) {
        world.player(id)->set_zone_id(0);
        world.player(id)->set_position(Position(5.0f, 5.0f));
        world.player(id)->add_item(ItemType::POTATO, 2, 0);
        world.player(id)->select_slot(8);
    }

    gifts.make_gift(1, 2);
    delegate.clear();

    // Alice intenta proponerle de nuevo a Bob
    gifts.make_gift(1, 2);
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find("Ya tenes una propuesta"), std::string::npos);

    // Charlie intenta proponerle a Bob mientras Bob tiene la propuesta de Alice
    delegate.clear();
    gifts.make_gift(3, 2);
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find("ya tiene un regalo pendiente"),
              std::string::npos);

    // Bob intenta proponerle a Charlie mientras tiene una propuesta pendiente de responder
    delegate.clear();
    gifts.make_gift(2, 3);
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find("Tenes un regalo pendiente por responder"),
              std::string::npos);
}

TEST(GiftTest, AcceptGiftTransfersItemAtomically) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    world.player(1)->add_item(ItemType::POTATO, 2, 2);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    delegate.clear();

    // Bob acepta
    EXPECT_TRUE(gifts.handle_command(2, "/accept"));

    EXPECT_EQ(world.player(1)->count_item(ItemType::POTATO), 1u);
    EXPECT_EQ(world.player(2)->count_item(ItemType::POTATO), 1u);

    // Ambos deben recibir actualizacion de inventario
    EXPECT_EQ(delegate.inventory_updates.size(), 2u);

    // Mensajes de confirmacion
    ASSERT_EQ(delegate.delivered.size(), 2u);
    EXPECT_NE(delegate.delivered[0].message.find("bob acepto tu regalo"), std::string::npos);
    EXPECT_NE(delegate.delivered[1].message.find("Aceptaste el regalo de alice"),
              std::string::npos);
}

TEST(GiftTest, AcceptedGiftRecordsGiftReceivedEventAtTheReceiver) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));
    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));
    world.player(1)->add_item(ItemType::POTATO, 2, 2);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    gifts.handle_command(2, "/accept");

    const std::vector<GameEvent> recorded = events.take();
    ASSERT_EQ(recorded.size(), 1u);
    EXPECT_EQ(recorded[0].type, GameEventType::GIFT_RECEIVED);
    EXPECT_EQ(recorded[0].actor_id, 2u);
    EXPECT_EQ(recorded[0].zone_id, 0u);
    EXPECT_EQ(recorded[0].tile_x, 5u);
    EXPECT_EQ(recorded[0].tile_y, 5u);
}

TEST(GiftTest, DeclinedGiftRecordsNoEvent) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));
    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));
    world.player(1)->add_item(ItemType::POTATO, 2, 0);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    gifts.handle_command(2, "/decline");

    EXPECT_TRUE(events.take().empty());
}

TEST(GiftTest, DeclineGiftCancelsProposal) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    world.player(1)->add_item(ItemType::POTATO, 2, 0);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    delegate.clear();

    EXPECT_TRUE(gifts.handle_command(2, "/decline"));

    // Nadie perdio ni gano items
    EXPECT_EQ(world.player(1)->count_item(ItemType::POTATO), 2u);
    EXPECT_EQ(world.player(2)->count_item(ItemType::POTATO), 0u);

    ASSERT_EQ(delegate.delivered.size(), 2u);
    EXPECT_NE(delegate.delivered[0].message.find("bob rechazo tu regalo"), std::string::npos);
    EXPECT_NE(delegate.delivered[1].message.find("Rechazaste el regalo de alice"),
              std::string::npos);

    // Si intenta aceptar ahora, ya no hay nada
    delegate.clear();
    EXPECT_TRUE(gifts.handle_command(2, "/accept"));
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find("No tenes ningun regalo pendiente"),
              std::string::npos);
}

TEST(GiftTest, AutoCancelWhenPlayersMoveAway) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    world.player(1)->add_item(ItemType::POTATO, 2, 0);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    delegate.clear();

    // Bob se aleja
    world.player(2)->set_position(Position(20.0f, 20.0f));
    gifts.update_distances();

    ASSERT_EQ(delegate.delivered.size(), 2u);
    EXPECT_NE(delegate.delivered[0].message.find("cancelado porque se alejaron"),
              std::string::npos);
    EXPECT_NE(delegate.delivered[1].message.find("cancelado porque se alejaron"),
              std::string::npos);

    // Intentar /accept falla porque ya se cancelo
    delegate.clear();
    EXPECT_TRUE(gifts.handle_command(2, "/accept"));
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find("No tenes ningun regalo pendiente"),
              std::string::npos);
}

TEST(GiftTest, CancelOnPlayerLeft) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    world.player(1)->add_item(ItemType::POTATO, 2, 0);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    delegate.clear();

    // Alice se desconecta
    gifts.cancel_player_gifts(1);

    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_EQ(delegate.delivered_recipients[0], 2u);
    EXPECT_NE(delegate.delivered[0].message.find("intercambio de regalo fue cancelado"),
              std::string::npos);
}

TEST(GiftTest, AcceptRejectsWhenGiverSwitchesSlot) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    world.player(1)->add_item(ItemType::POTATO, 2, 0);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    delegate.clear();

    // Alice cambia al slot de la regadera antes de que Bob acepte
    world.player(1)->select_slot(1);

    EXPECT_TRUE(gifts.handle_command(2, "/accept"));

    ASSERT_EQ(delegate.delivered.size(), 2u);
    EXPECT_NE(delegate.delivered[0].message.find("Ya no tenes el objeto equipado"),
              std::string::npos);
    EXPECT_NE(delegate.delivered[1].message.find("ya no tiene el objeto disponible"),
              std::string::npos);

    // No se transfirio nada
    EXPECT_EQ(world.player(1)->count_item(ItemType::POTATO), 2u);
    EXPECT_EQ(world.player(2)->count_item(ItemType::POTATO), 0u);
}

TEST(GiftTest, ProposeRejectsUnconsciousPlayers) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    world.player(1)->add_item(ItemType::POTATO, 2, 0);
    world.player(1)->select_slot(8);

    // Emisor inconsciente (energia = 0)
    world.set_player_energy(1, 0);
    gifts.make_gift(1, 2);

    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find(
                      "No podes realizar acciones porque no tenes energia"),
              std::string::npos);

    // Recupera energia, pero el receptor esta inconsciente
    world.set_player_energy(1, 100);
    world.set_player_health(2, 0);
    delegate.clear();

    gifts.make_gift(1, 2);
    ASSERT_EQ(delegate.delivered.size(), 1u);
    EXPECT_NE(delegate.delivered[0].message.find("El jugador esta inconsciente"),
              std::string::npos);
}

TEST(GiftTest, PreservesQualityAndStacksIntoExistingSlot) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    // Bob ya tiene 2 papas de calidad dorada (calidad 2) en su slot 8
    world.player(2)->add_item(ItemType::POTATO, 2, 2);

    // Alice tiene 10 papas de calidad dorada (calidad 2) en su slot 8
    world.player(1)->add_item(ItemType::POTATO, 10, 2);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    delegate.clear();

    EXPECT_TRUE(gifts.handle_command(2, "/accept"));

    // Alice ahora tiene 9, Bob ahora tiene 3 (se apilo en la misma pila con calidad 2)
    EXPECT_EQ(world.player(1)->count_item(ItemType::POTATO), 9u);
    EXPECT_EQ(world.player(2)->count_item(ItemType::POTATO), 3u);

    const Inventory inv_bob = world.player(2)->to_inventory();
    EXPECT_EQ(inv_bob.slots[8].type, ItemType::POTATO);
    EXPECT_EQ(inv_bob.slots[8].quantity, 3u);
    EXPECT_EQ(inv_bob.slots[8].quality, 2u);
}

TEST(GiftTest, SingleItemGiftEmptiesGiverSlot) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    // Alice tiene exactamente 1 frutilla
    world.player(1)->add_item(ItemType::STRAWBERRY, 1, 0);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    delegate.clear();

    EXPECT_TRUE(gifts.handle_command(2, "/accept"));

    // El slot de Alice ahora queda vacio (NONE)
    EXPECT_EQ(world.player(1)->count_item(ItemType::STRAWBERRY), 0u);
    EXPECT_EQ(world.player(1)->get_equipped_slot().type, ItemType::NONE);
    EXPECT_EQ(world.player(1)->get_equipped_slot().quantity, 0u);

    EXPECT_EQ(world.player(2)->count_item(ItemType::STRAWBERRY), 1u);
}

TEST(GiftTest, HandlesCommandWithTrailingWhitespaceAndArguments) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    world.player(1)->add_item(ItemType::POTATO, 2, 0);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    delegate.clear();

    // Bob escribe "/accept gracias!" con argumentos extra
    EXPECT_TRUE(gifts.handle_command(2, "/accept gracias!"));
    EXPECT_EQ(world.player(2)->count_item(ItemType::POTATO), 1u);

    // Un comando no relacionado retorna false (no lo captura GiftManager)
    EXPECT_FALSE(gifts.handle_command(2, "/comprar vacas 1"));
}

TEST(GiftTest, AutoCancelWhenPlayerChangesZone) {
    GameEventLog events;
    World world(load_test_map(), events);
    FakeDelegate delegate;
    GiftManager gifts(world, delegate, events);

    ASSERT_TRUE(world.add_player(1, "alice"));
    ASSERT_TRUE(world.add_player(2, "bob"));

    world.player(1)->set_zone_id(0);
    world.player(2)->set_zone_id(0);
    world.player(1)->set_position(Position(5.0f, 5.0f));
    world.player(2)->set_position(Position(5.5f, 5.0f));

    world.player(1)->add_item(ItemType::POTATO, 2, 0);
    world.player(1)->select_slot(8);

    gifts.make_gift(1, 2);
    delegate.clear();

    // Alice cambia de zona (ej. cruza portal al pueblo, zona 1), aunque mantenga coordenadas
    world.player(1)->set_zone_id(1);
    gifts.update_distances();

    ASSERT_EQ(delegate.delivered.size(), 2u);
    EXPECT_NE(delegate.delivered[0].message.find("cancelado porque se alejaron"),
              std::string::npos);
    EXPECT_NE(delegate.delivered[1].message.find("cancelado porque se alejaron"),
              std::string::npos);
}

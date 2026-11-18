#include "game/farm/animal.h"

#include <stdexcept>

#include <gtest/gtest.h>

TEST(AnimalTest, TableMatchesEnunciadoSpecs) {
    const AnimalData* cow = animal_data(AnimalType::COW);
    ASSERT_NE(cow, nullptr);
    EXPECT_STREQ(cow->name, "vaca");
    EXPECT_EQ(cow->product, ItemType::MILK);
    EXPECT_EQ(cow->production_interval_days, 2);
    EXPECT_TRUE(cow->requires_interaction);
    EXPECT_EQ(cow->purchase_price, 80u);
    EXPECT_EQ(cow->product_sell_price, 30u);
    EXPECT_EQ(cow->max_per_farm, 5);

    const AnimalData* hen = animal_data(AnimalType::HEN);
    ASSERT_NE(hen, nullptr);
    EXPECT_STREQ(hen->name, "gallina");
    EXPECT_EQ(hen->product, ItemType::EGG);
    EXPECT_EQ(hen->production_interval_days, 1);
    EXPECT_FALSE(hen->requires_interaction);
    EXPECT_EQ(hen->purchase_price, 20u);
    EXPECT_EQ(hen->product_sell_price, 3u);
    EXPECT_EQ(hen->max_per_farm, 10);
}

TEST(AnimalTest, CowProductionCycle) {
    Animal cow(AnimalType::COW);
    EXPECT_FALSE(cow.is_ready());
    EXPECT_EQ(cow.get_days_since_product(), 0);
    EXPECT_EQ(cow.collect(), ItemType::NONE);

    // Dia 1: todavia no lista (intervalo es 2)
    EXPECT_FALSE(cow.advance_day());
    EXPECT_FALSE(cow.is_ready());
    EXPECT_EQ(cow.get_days_since_product(), 1);
    EXPECT_EQ(cow.collect(), ItemType::NONE);

    // Dia 2: pasa a lista en esta llamada
    EXPECT_TRUE(cow.advance_day());
    EXPECT_TRUE(cow.is_ready());
    EXPECT_EQ(cow.get_days_since_product(), 2);

    // Un advance adicional no incrementa de mas ni repite la transicion a lista
    EXPECT_FALSE(cow.advance_day());
    EXPECT_TRUE(cow.is_ready());

    // Ordeñar / recolectar da leche y resetea el contador
    EXPECT_EQ(cow.collect(), ItemType::MILK);
    EXPECT_FALSE(cow.is_ready());
    EXPECT_EQ(cow.get_days_since_product(), 0);

    // Segundo collect inmediato sin esperar dias no da nada
    EXPECT_EQ(cow.collect(), ItemType::NONE);
}

TEST(AnimalTest, HenProductionCycle) {
    Animal hen(AnimalType::HEN);
    EXPECT_FALSE(hen.is_ready());
    EXPECT_EQ(hen.get_days_since_product(), 0);

    // Dia 1: la gallina produce todos los dias (intervalo 1)
    EXPECT_TRUE(hen.advance_day());
    EXPECT_TRUE(hen.is_ready());

    // Recolectar huevo
    EXPECT_EQ(hen.collect(), ItemType::EGG);
    EXPECT_FALSE(hen.is_ready());
    EXPECT_EQ(hen.get_days_since_product(), 0);
}

TEST(AnimalTest, MakeReadyForcesProduction) {
    Animal cow(AnimalType::COW);
    EXPECT_FALSE(cow.is_ready());
    cow.make_ready();
    EXPECT_TRUE(cow.is_ready());
    EXPECT_EQ(cow.collect(), ItemType::MILK);
}

TEST(AnimalTest, UnknownAnimal) {
    EXPECT_EQ(animal_data(AnimalType::NONE), nullptr);
    EXPECT_STREQ(animal_name(AnimalType::NONE), "desconocido");

    Animal invalid(AnimalType::NONE);
    EXPECT_THROW(invalid.get_animal_data(), std::runtime_error);
}

#include "game/farm/farm.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "game/farm/crop.h"

// Una celda que nadie toco no esta en la Farm, y por lo tanto no esta arada.
TEST(FarmTest, VirginTileIsNotTilled) {
    Farm farm;

    EXPECT_FALSE(farm.is_tilled(TilePos{3, 5}));
    EXPECT_TRUE(farm.soil().empty());
}

TEST(FarmTest, TillMakesTheTileTilled) {
    Farm farm;

    farm.till(TilePos{3, 5});

    EXPECT_TRUE(farm.is_tilled(TilePos{3, 5}));
    EXPECT_EQ(farm.soil().size(), 1u);
    // Recien arada: sin regar y sin cultivo.
    EXPECT_FALSE(farm.is_watered(TilePos{3, 5}));
    EXPECT_EQ(farm.soil().at(TilePos{3, 5}).crop, CropType::NONE);
}

// Arar es por celda: la de al lado sigue virgen.
TEST(FarmTest, TillOnlyAffectsItsOwnTile) {
    Farm farm;

    farm.till(TilePos{3, 5});

    EXPECT_FALSE(farm.is_tilled(TilePos{4, 5}));
    EXPECT_FALSE(farm.is_tilled(TilePos{3, 4}));
    // x e y no se confunden entre si.
    EXPECT_FALSE(farm.is_tilled(TilePos{5, 3}));
}

// Volver a arar una celda tratada no la resetea: lo que tenia encima sigue ahi.
TEST(FarmTest, TillTwiceKeepsTheStateOfTheTile) {
    Farm farm;

    farm.till(TilePos{3, 5});
    EXPECT_TRUE(farm.water(TilePos{3, 5}, 0));
    farm.till(TilePos{3, 5});

    EXPECT_EQ(farm.soil().size(), 1u);
    EXPECT_TRUE(farm.is_watered(TilePos{3, 5}));
}

// Regar el pasto no existe: sobre tierra sin tratar no pasa nada, y sobre todo
// no se crea un surco.
TEST(FarmTest, WaterOnUntilledTileDoesNothing) {
    Farm farm;

    EXPECT_FALSE(farm.water(TilePos{3, 5}, 0));

    EXPECT_FALSE(farm.is_watered(TilePos{3, 5}));
    EXPECT_FALSE(farm.is_tilled(TilePos{3, 5}));
    EXPECT_TRUE(farm.soil().empty());
}

TEST(FarmTest, WaterOnTilledTileWetsIt) {
    Farm farm;

    farm.till(TilePos{3, 5});
    EXPECT_FALSE(farm.is_watered(TilePos{3, 5}));

    EXPECT_TRUE(farm.water(TilePos{3, 5}, 0));

    EXPECT_TRUE(farm.is_watered(TilePos{3, 5}));
    // Regar no ara la de al lado.
    EXPECT_FALSE(farm.is_watered(TilePos{4, 5}));
}

// El map es ordenado a proposito: el snapshot sale siempre en el mismo orden,
// asi el cliente y los tests no dependen de en que orden se araron las celdas.
TEST(FarmTest, SoilIsIteratedInTileOrder) {
    Farm farm;

    farm.till(TilePos{9, 1});
    farm.till(TilePos{2, 7});
    farm.till(TilePos{2, 3});

    std::vector<TilePos> seen;
    for (const auto& [tile, plot]: farm.soil()) {
        seen.push_back(tile);
    }

    ASSERT_EQ(seen.size(), 3u);
    // Primero por x, despues por y: es el orden que da el operator<=> por defecto.
    EXPECT_EQ(seen[0], (TilePos{2, 3}));
    EXPECT_EQ(seen[1], (TilePos{2, 7}));
    EXPECT_EQ(seen[2], (TilePos{9, 1}));
}

// --- Tabla de cultivos ---

// Los numeros son los del enunciado: si alguien los cambia, se entera aca.
TEST(CropTableTest, MatchesTheEnunciado) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    EXPECT_EQ(strawberry->waterings_per_day, 2u);
    EXPECT_EQ(strawberry->days_to_harvest, 4u);
    EXPECT_EQ(strawberry->base_price, 25u);
    // La unica que vuelve a dar sin replantar.
    EXPECT_EQ(strawberry->regrow_days, 2u);

    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);
    EXPECT_EQ(green_onion->waterings_per_day, 3u);
    EXPECT_EQ(green_onion->days_to_harvest, 2u);
    EXPECT_EQ(green_onion->base_price, 12u);

    const CropData* potato = crop_data(CropType::POTATO);
    ASSERT_NE(potato, nullptr);
    EXPECT_EQ(potato->waterings_per_day, 2u);
    EXPECT_EQ(potato->days_to_harvest, 3u);
    EXPECT_EQ(potato->base_price, 18u);
    // La unica que tolera saltear un riego.
    EXPECT_TRUE(potato->tolerates_skipped_watering);

    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(pumpkin, nullptr);
    EXPECT_EQ(pumpkin->waterings_per_day, 1u);
    EXPECT_EQ(pumpkin->days_to_harvest, 7u);
    EXPECT_EQ(pumpkin->base_price, 50u);
}

// Tierra sin plantar no es un cultivo.
TEST(CropTableTest, NoneIsNotACrop) { EXPECT_EQ(crop_data(CropType::NONE), nullptr); }

// Cada semilla planta su cultivo y ningun cultivo queda sin semilla.
TEST(CropTableTest, EverySeedPlantsItsCrop) {
    ASSERT_EQ(all_crops().size(), CROP_COUNT);

    for (const CropData& crop: all_crops()) {
        EXPECT_EQ(crop_from_seed(crop.seed), crop.type);
        EXPECT_NE(crop.seed, ItemType::NONE);
        EXPECT_NE(crop.product, ItemType::NONE);
        // La semilla y el producto son items distintos: uno se consume al
        // plantar y el otro aparece al cosechar.
        EXPECT_NE(crop.seed, crop.product);
    }
}

// Una herramienta o un mineral no plantan nada.
TEST(CropTableTest, NonSeedItemsPlantNothing) {
    EXPECT_EQ(crop_from_seed(ItemType::NONE), CropType::NONE);
    EXPECT_EQ(crop_from_seed(ItemType::HOE), CropType::NONE);
    EXPECT_EQ(crop_from_seed(ItemType::COAL), CropType::NONE);
    // El fruto cosechado tampoco: no se replanta una frutilla.
    EXPECT_EQ(crop_from_seed(ItemType::STRAWBERRY), CropType::NONE);
}

// La tabla esta en el mismo orden que CropType, que es lo que dice el comentario
// de crop.cpp: asi se puede leer una al lado de la otra sin sorpresas.
TEST(CropTableTest, IsOrderedLikeTheCropTypeEnum) {
    ASSERT_EQ(all_crops().size(), CROP_COUNT);

    for (std::size_t i = 0; i < CROP_COUNT; ++i) {
        EXPECT_EQ(all_crops()[i].type, static_cast<CropType>(i + 1)) << "fila " << i;
    }
}

// Los cuatro CropType estan en la tabla y nada mas que esos cuatro: si alguien
// suma un cultivo al enum y se olvida de la tabla, se entera aca.
TEST(CropTableTest, EveryCropTypeIsInTheTable) {
    for (std::size_t i = 1; i <= CROP_COUNT; ++i) {
        EXPECT_NE(crop_data(static_cast<CropType>(i)), nullptr) << "CropType " << i;
    }

    EXPECT_EQ(crop_data(static_cast<CropType>(CROP_COUNT + 1)), nullptr);
    EXPECT_EQ(crop_data(static_cast<CropType>(0xFF)), nullptr);
}

// crop_data devuelve un puntero a la tabla misma, no a una copia temporal: el
// que lo guarda no se queda con basura.
TEST(CropTableTest, CropDataPointsIntoTheTable) {
    const CropData* table = all_crops().data();

    for (std::size_t i = 0; i < CROP_COUNT; ++i) {
        EXPECT_EQ(crop_data(table[i].type), &table[i]) << "fila " << i;
    }

    // Y la tabla es siempre la misma: dos llamadas no devuelven dos arrays.
    EXPECT_EQ(all_crops().data(), table);
}

// Ni dos filas con el mismo cultivo, ni dos cultivos compartiendo semilla o
// producto: las busquedas lineales devuelven la primera, asi que un duplicado
// dejaria una fila muerta.
TEST(CropTableTest, TypesSeedsAndProductsAreUnique) {
    const std::array<CropData, CROP_COUNT>& crops = all_crops();

    for (std::size_t i = 0; i < CROP_COUNT; ++i) {
        for (std::size_t j = i + 1; j < CROP_COUNT; ++j) {
            EXPECT_NE(crops[i].type, crops[j].type) << "filas " << i << " y " << j;
            EXPECT_NE(crops[i].seed, crops[j].seed) << "filas " << i << " y " << j;
            EXPECT_NE(crops[i].product, crops[j].product) << "filas " << i << " y " << j;
            // Tampoco la semilla de uno puede ser el producto de otro.
            EXPECT_NE(crops[i].seed, crops[j].product) << "filas " << i << " y " << j;
            EXPECT_NE(crops[i].product, crops[j].seed) << "filas " << i << " y " << j;
        }
    }
}

// Numeros usables: un cultivo que pide cero riegos o esta listo en cero dias no
// es un cultivo, y uno que vale cero monedas no se puede vender.
TEST(CropTableTest, TheNumbersAreUsable) {
    for (const CropData& crop: all_crops()) {
        const int type = static_cast<int>(crop.type);
        EXPECT_GE(crop.waterings_per_day, 1u) << "cultivo " << type;
        EXPECT_GE(crop.days_to_harvest, 1u) << "cultivo " << type;
        EXPECT_GT(crop.base_price, 0u) << "cultivo " << type;
        // Ninguna herramienta puede ser semilla ni producto: las herramientas no
        // se sacan del inventario.
        EXPECT_NE(crop.seed, ItemType::HOE) << "cultivo " << type;
        EXPECT_NE(crop.seed, ItemType::WATERING_CAN) << "cultivo " << type;
        EXPECT_NE(crop.product, ItemType::PICKAXE) << "cultivo " << type;
        EXPECT_NE(crop.product, ItemType::SWORD) << "cultivo " << type;
    }
}

// Solo la frutilla rinde sin replantar; en las otras tres la celda queda vacia.
TEST(CropTableTest, OnlyTheStrawberryRegrows) {
    for (const CropData& crop: all_crops()) {
        if (crop.type == CropType::STRAWBERRY) {
            EXPECT_GT(crop.regrow_days, 0u);
        } else {
            EXPECT_EQ(crop.regrow_days, 0u) << "cultivo " << static_cast<int>(crop.type);
        }
    }
}

// Y solo la papa tolera saltearse un riego.
TEST(CropTableTest, OnlyThePotatoToleratesSkippedWatering) {
    for (const CropData& crop: all_crops()) {
        EXPECT_EQ(crop.tolerates_skipped_watering, crop.type == CropType::POTATO)
                << "cultivo " << static_cast<int>(crop.type);
    }
}

// Barrido de todo el ItemType: plantan las cuatro semillas y nada mas. Asi, si
// alguien agrega un item con un valor repetido (el compilador no lo impide),
// no se vuelve plantable de rebote.
TEST(CropTableTest, OnlyTheFourSeedsPlantSomething) {
    int plantables = 0;

    for (int raw = 0; raw <= 0xFF; ++raw) {
        const ItemType item = static_cast<ItemType>(raw);
        const CropType planted = crop_from_seed(item);
        if (planted == CropType::NONE) {
            continue;
        }

        ++plantables;
        // Lo que planta tiene que estar en la tabla y pedir justo esa semilla.
        const CropData* data = crop_data(planted);
        ASSERT_NE(data, nullptr) << "item " << raw;
        EXPECT_EQ(data->seed, item) << "item " << raw;
    }

    EXPECT_EQ(plantables, static_cast<int>(CROP_COUNT));
}

// --- Reglas de cada cultivo ---

// El agua del dia alcanza cuando se cumplio la cuota de la planta.
TEST(CropRulesTest, WateringIsEnoughWhenTheDayQuotaIsMet) {
    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);

    // Pide 3 y no perdona ninguno.
    EXPECT_FALSE(green_onion->was_watered_enough(0));
    EXPECT_FALSE(green_onion->was_watered_enough(2));
    EXPECT_TRUE(green_onion->was_watered_enough(3));
    // Regar de mas no rompe nada.
    EXPECT_TRUE(green_onion->was_watered_enough(5));
}

// La papa es la unica que crece habiendo salteado un riego.
TEST(CropRulesTest, ThePotatoForgivesOneWatering) {
    const CropData* potato = crop_data(CropType::POTATO);
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(potato, nullptr);
    ASSERT_NE(strawberry, nullptr);

    // Las dos piden 2 riegos por dia.
    ASSERT_EQ(potato->waterings_per_day, strawberry->waterings_per_day);

    EXPECT_TRUE(potato->was_watered_enough(1));
    EXPECT_FALSE(strawberry->was_watered_enough(1));

    // Ni la papa crece sin una gota de agua.
    EXPECT_FALSE(potato->was_watered_enough(0));
}

TEST(CropRulesTest, IsReadyAfterItsDays) {
    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(pumpkin, nullptr);

    EXPECT_FALSE(pumpkin->is_ready(0));
    EXPECT_FALSE(pumpkin->is_ready(6));
    EXPECT_TRUE(pumpkin->is_ready(7));
    // Una planta lista no deja de estarlo si nadie la cosecha.
    EXPECT_TRUE(pumpkin->is_ready(30));
}

// El progreso no baja nunca y llega al 100 el dia de la cosecha, sin importar
// cuantos dias tarde el cultivo.
TEST(CropRulesTest, GrowthPercentRisesUntilTheHundred) {
    for (const CropData& crop: all_crops()) {
        const int type = static_cast<int>(crop.type);
        EXPECT_EQ(crop.growth_percent(0), 0u) << "cultivo " << type;

        uint8_t previous = 0;
        for (uint8_t day = 0; day <= crop.days_to_harvest; ++day) {
            const uint8_t percent = crop.growth_percent(day);
            EXPECT_GE(percent, previous) << "cultivo " << type;
            EXPECT_LE(percent, 100u) << "cultivo " << type;
            previous = percent;
        }

        EXPECT_EQ(crop.growth_percent(crop.days_to_harvest), 100u) << "cultivo " << type;
        // Y una planta lista no pasa del 100 si nadie la cosecha.
        EXPECT_EQ(crop.growth_percent(250), 100u) << "cultivo " << type;
    }
}

// El 100 es exclusivo de la planta lista: el dia de antes todavia no llega,
// aunque la division redondee para abajo.
TEST(CropRulesTest, GrowthPercentReachesTheHundredOnlyWhenReady) {
    for (const CropData& crop: all_crops()) {
        const uint8_t last_day = static_cast<uint8_t>(crop.days_to_harvest - 1);
        EXPECT_LT(crop.growth_percent(last_day), 100u) << "cultivo " << static_cast<int>(crop.type);
    }
}

// Las ventanas reparten el dia en partes iguales.
TEST(CropRulesTest, WateringWindowsSplitTheDay) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(strawberry, nullptr);
    ASSERT_NE(pumpkin, nullptr);

    // Dos riegos: el corte esta a la mitad del dia.
    EXPECT_EQ(strawberry->watering_window(0), 0u);
    EXPECT_EQ(strawberry->watering_window(DAY_LENGTH_MINUTES / 2 - 1), 0u);
    EXPECT_EQ(strawberry->watering_window(DAY_LENGTH_MINUTES / 2), 1u);
    // Las 2:00 justas siguen siendo la ultima ventana, no una nueva.
    EXPECT_EQ(strawberry->watering_window(DAY_LENGTH_MINUTES), 1u);

    // Un solo riego: el dia entero es una ventana.
    EXPECT_EQ(pumpkin->watering_window(0), 0u);
    EXPECT_EQ(pumpkin->watering_window(DAY_LENGTH_MINUTES), 0u);
}

// --- Animales en la granja ---

TEST(FarmAnimalsTest, StartsEmpty) {
    Farm farm;

    EXPECT_TRUE(farm.get_animals().empty());
    EXPECT_EQ(farm.animal_count(AnimalType::COW), 0u);
    EXPECT_EQ(farm.animal_capacity(AnimalType::COW), 5u);
    EXPECT_EQ(farm.animal_capacity(AnimalType::HEN), 10u);
}

TEST(FarmAnimalsTest, AddsAnimalsAndRespectsPerFarmCap) {
    Farm farm;

    for (int i = 0; i < 5; ++i) {
        EXPECT_TRUE(farm.add_animal(AnimalType::COW));
    }
    EXPECT_FALSE(farm.add_animal(AnimalType::COW));
    EXPECT_EQ(farm.animal_count(AnimalType::COW), 5u);
    EXPECT_EQ(farm.animal_capacity(AnimalType::COW), 0u);

    EXPECT_TRUE(farm.add_animal(AnimalType::HEN));
    EXPECT_EQ(farm.animal_count(AnimalType::HEN), 1u);
    EXPECT_EQ(farm.animal_capacity(AnimalType::HEN), 9u);
    EXPECT_EQ(farm.get_animals().size(), 6u);
}

TEST(FarmAnimalsTest, RejectsInvalidAnimalType) {
    Farm farm;

    EXPECT_FALSE(farm.add_animal(AnimalType::NONE));
    EXPECT_EQ(farm.animal_count(AnimalType::NONE), 0u);
    EXPECT_EQ(farm.animal_capacity(AnimalType::NONE), 0u);
    EXPECT_TRUE(farm.get_animals().empty());
}

TEST(FarmAnimalsTest, AdvancingTheDayAdvancesEveryAnimal) {
    Farm farm;
    ASSERT_TRUE(farm.add_animal(AnimalType::COW));
    ASSERT_TRUE(farm.add_animal(AnimalType::HEN));

    farm.advance_animals_day();

    ASSERT_EQ(farm.get_animals().size(), 2u);
    EXPECT_EQ(farm.get_animals()[0].get_days_since_product(), 1u);
    EXPECT_FALSE(farm.get_animals()[0].is_ready());
    EXPECT_EQ(farm.get_animals()[1].get_days_since_product(), 1u);
    EXPECT_TRUE(farm.get_animals()[1].is_ready());

    farm.advance_animals_day();

    EXPECT_TRUE(farm.get_animals()[0].is_ready());
    EXPECT_EQ(farm.get_animals()[1].get_days_since_product(), 1u);
}

TEST(FarmAnimalsTest, RemoveAnimalRemovesOneOfTheRequestedType) {
    Farm farm;
    ASSERT_TRUE(farm.add_animal(AnimalType::COW));
    ASSERT_TRUE(farm.add_animal(AnimalType::COW));
    ASSERT_TRUE(farm.add_animal(AnimalType::HEN));

    EXPECT_TRUE(farm.remove_animal(AnimalType::COW));

    EXPECT_EQ(farm.animal_count(AnimalType::COW), 1u);
    EXPECT_EQ(farm.animal_count(AnimalType::HEN), 1u);

    EXPECT_TRUE(farm.remove_animal(AnimalType::HEN));
    EXPECT_FALSE(farm.remove_animal(AnimalType::HEN));
    EXPECT_FALSE(farm.remove_animal(AnimalType::NONE));
    EXPECT_EQ(farm.get_animals().size(), 1u);
}

TEST(FarmAnimalsTest, CollectsOnlyReadyAnimalsOfTheRequestedType) {
    Farm farm;
    ASSERT_TRUE(farm.add_animal(AnimalType::COW));
    ASSERT_TRUE(farm.add_animal(AnimalType::HEN));
    farm.advance_animals_day();

    EXPECT_EQ(farm.ready_animal_count(AnimalType::COW), 0u);
    EXPECT_EQ(farm.ready_animal_count(AnimalType::HEN), 1u);

    EXPECT_EQ(farm.collect_ready(AnimalType::COW, 1), 0u);
    EXPECT_EQ(farm.collect_ready(AnimalType::HEN, 1), 1u);
    EXPECT_EQ(farm.ready_animal_count(AnimalType::HEN), 0u);

    EXPECT_EQ(farm.collect_ready(AnimalType::HEN, 1), 0u);
}

TEST(FarmAnimalsTest, CollectsReadyAnimalsUpToTheRequestedQuantity) {
    Farm farm;
    for (int i = 0; i < 3; ++i) {
        ASSERT_TRUE(farm.add_animal(AnimalType::HEN));
    }
    farm.advance_animals_day();

    EXPECT_EQ(farm.collect_ready(AnimalType::HEN, 2), 2u);
    EXPECT_EQ(farm.ready_animal_count(AnimalType::HEN), 1u);
}

TEST(FarmAnimalsTest, AdvanceDayReportCountsReadyAnimals) {
    Farm farm;
    ASSERT_TRUE(farm.add_animal(AnimalType::COW));
    ASSERT_TRUE(farm.add_animal(AnimalType::HEN));

    const AnimalDayReport first = farm.advance_animals_day();

    EXPECT_EQ(first.ready_cows, 0u);
    EXPECT_EQ(first.ready_hens, 1u);

    const AnimalDayReport second = farm.advance_animals_day();

    EXPECT_EQ(second.ready_cows, 1u);
    EXPECT_EQ(second.ready_hens, 1u);
}

TEST(FarmAnimalsTest, SaveAndRestorePreservesAnimals) {
    Farm farm;
    ASSERT_TRUE(farm.add_animal(AnimalType::COW));
    ASSERT_TRUE(farm.add_animal(AnimalType::HEN));
    farm.advance_animals_day();

    const std::vector<AnimalSave> saved = farm.animals_to_save();
    ASSERT_EQ(saved.size(), 2u);
    EXPECT_EQ(saved[0].type, AnimalType::COW);
    EXPECT_EQ(saved[0].days_since_product, 1u);
    EXPECT_EQ(saved[1].type, AnimalType::HEN);
    EXPECT_EQ(saved[1].days_since_product, 1u);

    Farm restored;
    restored.restore_animals(saved);
    ASSERT_EQ(restored.get_animals().size(), 2u);
    EXPECT_EQ(restored.get_animals()[0].get_type(), AnimalType::COW);
    EXPECT_EQ(restored.get_animals()[0].get_days_since_product(), 1u);
    EXPECT_EQ(restored.get_animals()[1].get_type(), AnimalType::HEN);
    EXPECT_EQ(restored.get_animals()[1].get_days_since_product(), 1u);
}

TEST(FarmAnimalsTest, RestoreSkipsInvalidAnimalTypes) {
    Farm farm;
    const std::vector<AnimalSave> saved = {
            AnimalSave{AnimalType::NONE, 3},
            AnimalSave{AnimalType::COW, 2},
    };

    farm.restore_animals(saved);

    ASSERT_EQ(farm.get_animals().size(), 1u);
    EXPECT_EQ(farm.get_animals()[0].get_type(), AnimalType::COW);
    EXPECT_EQ(farm.get_animals()[0].get_days_since_product(), 2u);
}

TEST(FarmAnimalsTest, AddAnimalWithCustomPosition) {
    Farm farm;
    const Position custom_pos{12.5f, 7.5f};
    ASSERT_TRUE(farm.add_animal(AnimalType::COW, custom_pos));

    ASSERT_EQ(farm.get_animals().size(), 1u);
    EXPECT_FLOAT_EQ(farm.get_animals()[0].get_position().x, custom_pos.x);
    EXPECT_FLOAT_EQ(farm.get_animals()[0].get_position().y, custom_pos.y);
}

TEST(FarmAnimalsTest, FindAnimalsInReachFiltersByRadius) {
    Farm farm;
    // Vaca cerca de (10.0, 10.0) a distancia 1.0
    ASSERT_TRUE(farm.add_animal(AnimalType::COW, Position{10.0f, 9.0f}));
    // Vaca lejos de (10.0, 10.0) a distancia 5.0
    ASSERT_TRUE(farm.add_animal(AnimalType::COW, Position{10.0f, 15.0f}));

    const Position player_pos{10.0f, 10.0f};
    const std::vector<Animal*> in_reach = farm.find_animals_in_reach(player_pos, 2.0f);

    ASSERT_EQ(in_reach.size(), 1u);
    ASSERT_NE(in_reach[0], nullptr);
    EXPECT_FLOAT_EQ(in_reach[0]->get_position().y, 9.0f);
}

// Pide agua hasta que recibe el riego de la ventana en la que esta.
TEST(CropRulesTest, NeedsWaterUntilTheWindowIsServed) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);

    const uint16_t morning = 0;
    const uint16_t afternoon = DAY_LENGTH_MINUTES / 2;

    // Arranca el dia pidiendo agua.
    EXPECT_TRUE(strawberry->needs_water_at(morning, 0));
    // Regada una vez, se aguanta hasta la ventana siguiente.
    EXPECT_FALSE(strawberry->needs_water_at(morning, 1));
    EXPECT_TRUE(strawberry->needs_water_at(afternoon, 1));
    // Cumplida la cuota del dia no vuelve a pedir.
    EXPECT_FALSE(strawberry->needs_water_at(afternoon, 2));
    EXPECT_FALSE(strawberry->needs_water_at(DAY_LENGTH_MINUTES, 2));

    // Regar las dos veces temprano deja las dos ventanas servidas: no adelanta
    // el crecimiento, pero tampoco obliga a volver con la regadera.
    EXPECT_TRUE(strawberry->was_watered_enough(2));
}

// --- Riego y crecimiento de la celda ---

class SoilGrowthTest: public ::testing::Test {
protected:
    Farm farm;
    TilePos tile{3, 5};

    // Minuto del dia en el que arranca la ventana de riego numero window.
    uint16_t window_start(const CropData& crop, uint8_t window) const {
        return static_cast<uint16_t>(window * DAY_LENGTH_MINUTES / crop.waterings_per_day);
    }

    // Riega la celda las veces que pide la planta, una por ventana del dia.
    void water_whole_day(const CropData& crop) {
        for (uint8_t i = 0; i < crop.waterings_per_day; ++i) {
            EXPECT_TRUE(farm.water(tile, window_start(crop, i))) << "riego " << static_cast<int>(i);
        }
    }

    // Un dia entero regado como corresponde.
    void live_a_watered_day(const CropData& crop) {
        water_whole_day(crop);
        farm.advance_day();
    }

    const SoilTile& plot() const { return farm.soil().at(tile); }

    // El progreso que viaja en el snapshot.
    uint8_t percent() const { return plot().growth_percent(crop_data(plot().crop)); }
};

// Recien plantada no tiene ni dias ni fase: el conteo arranca de cero.
TEST_F(SoilGrowthTest, APlantedTileStartsFromScratch) {
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY);

    EXPECT_EQ(plot().crop, CropType::STRAWBERRY);
    EXPECT_EQ(plot().days_growing, 0u);
    EXPECT_EQ(percent(), 0u);
    EXPECT_FALSE(plot().is_watered());
}

// El dia que la planta tomo el agua que pedia, crece.
TEST_F(SoilGrowthTest, AWateredDayGrowsThePlant) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY);

    live_a_watered_day(*strawberry);

    EXPECT_EQ(plot().days_growing, 1u);
    // Y el progreso acompaña: es lo que viaja en el snapshot.
    EXPECT_EQ(percent(), strawberry->growth_percent(1));
    EXPECT_GT(percent(), 0u);
}

// Saltearse un riego le cuesta el dia, pero no la vida: el enunciado no mata
// las plantas por sed.
TEST_F(SoilGrowthTest, AThirstyDayDoesNotGrowThePlantNorKillIt) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    ASSERT_EQ(strawberry->waterings_per_day, 2u);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY);

    // Uno de los dos riegos del dia.
    EXPECT_TRUE(farm.water(tile, window_start(*strawberry, 0)));
    farm.advance_day();

    EXPECT_EQ(plot().days_growing, 0u);
    EXPECT_EQ(percent(), 0u);
    EXPECT_EQ(plot().crop, CropType::STRAWBERRY);
}

// La papa es la unica que crece con un riego de dos.
TEST_F(SoilGrowthTest, ThePotatoGrowsWithOneWateringOutOfTwo) {
    const CropData* potato = crop_data(CropType::POTATO);
    ASSERT_NE(potato, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::POTATO);

    EXPECT_TRUE(farm.water(tile, window_start(*potato, 0)));
    farm.advance_day();

    EXPECT_EQ(plot().days_growing, 1u);
}

// La tierra se seca de noche: los riegos se cuentan por dia.
TEST_F(SoilGrowthTest, TheSoilDriesAtTheEndOfTheDay) {
    farm.till(tile);
    EXPECT_TRUE(farm.water(tile, 0));
    ASSERT_TRUE(farm.is_watered(tile));

    farm.advance_day();

    EXPECT_FALSE(farm.is_watered(tile));
    EXPECT_EQ(plot().waterings_today, 0u);
    // Y al dia siguiente vuelve a aceptar agua.
    EXPECT_TRUE(farm.water(tile, 0));
}

// Regar dos veces en la misma ventana no suma: el agua de mas no sirve.
TEST_F(SoilGrowthTest, WateringTwiceInTheSameWindowDoesNothing) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY);

    EXPECT_TRUE(farm.water(tile, 0));
    EXPECT_FALSE(farm.water(tile, 1));

    EXPECT_EQ(plot().waterings_today, 1u);
}

// Pero cada ventana pide su propio riego: el que riega a la mañana tiene que
// volver a la tarde.
TEST_F(SoilGrowthTest, EveryWindowAsksForItsOwnWatering) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY);

    EXPECT_TRUE(farm.water(tile, window_start(*strawberry, 0)));
    EXPECT_TRUE(farm.water(tile, window_start(*strawberry, 1)));
    // Cumplida la cuota del dia no acepta mas.
    EXPECT_FALSE(farm.water(tile, DAY_LENGTH_MINUTES));

    EXPECT_EQ(plot().waterings_today, 2u);
}

// La tierra arada sin plantar no tiene ventanas que cumplir: se moja de un
// riego y el segundo no hace nada.
TEST_F(SoilGrowthTest, BareSoilTakesASingleWatering) {
    farm.till(tile);

    EXPECT_TRUE(farm.water(tile, 0));
    EXPECT_FALSE(farm.water(tile, DAY_LENGTH_MINUTES / 2));

    EXPECT_TRUE(farm.is_watered(tile));
    EXPECT_EQ(plot().waterings_today, 1u);
}

// El recorrido completo: la frutilla llega a la ultima fase el dia que dice el
// enunciado, ni antes ni despues.
TEST_F(SoilGrowthTest, TheCropIsReadyAfterItsDays) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY);

    for (uint8_t day = 1; day < strawberry->days_to_harvest; ++day) {
        live_a_watered_day(*strawberry);
        EXPECT_FALSE(strawberry->is_ready(plot().days_growing)) << "dia " << static_cast<int>(day);
        EXPECT_LT(percent(), 100u) << "dia " << static_cast<int>(day);
    }

    live_a_watered_day(*strawberry);

    EXPECT_TRUE(strawberry->is_ready(plot().days_growing));
    EXPECT_EQ(percent(), 100u);
}

// Una planta lista deja de contar dias. Si siguiera contando, el uint8_t se
// desbordaria y la calabaza sin cosechar volveria a la fase 0.
TEST_F(SoilGrowthTest, AReadyCropStopsCountingDays) {
    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(pumpkin, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::PUMPKIN);

    // Hasta estar lista se riega normalmente.
    for (uint8_t day = 0; day < pumpkin->days_to_harvest; ++day) {
        live_a_watered_day(*pumpkin);
    }
    ASSERT_TRUE(pumpkin->is_ready(plot().days_growing));

    // Y despues, bastante mas de 255 dias esperando que la cosechen: con el
    // contador suelto daria la vuelta y volveria a recien plantada. Ya no toma
    // agua, asi que los dias pasan sin riego.
    for (int day = 0; day < 300; ++day) {
        EXPECT_FALSE(farm.water(tile, 0)) << "dia " << day;
        farm.advance_day();
    }

    EXPECT_EQ(plot().days_growing, pumpkin->days_to_harvest);
    EXPECT_EQ(percent(), 100u);
}

// Una planta lista no toma mas agua: no la hacia crecer y cobraba energia.
TEST_F(SoilGrowthTest, AReadyCropDoesNotTakeWater) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY);

    for (uint8_t day = 0; day < strawberry->days_to_harvest; ++day) {
        live_a_watered_day(*strawberry);
    }
    ASSERT_TRUE(strawberry->is_ready(plot().days_growing));

    // Ni a la mañana ni en ninguna otra ventana del dia.
    EXPECT_FALSE(farm.water(tile, 0));
    EXPECT_FALSE(farm.water(tile, DAY_LENGTH_MINUTES / 2));
    EXPECT_FALSE(farm.water(tile, DAY_LENGTH_MINUTES));

    EXPECT_EQ(plot().waterings_today, 0u);
    EXPECT_FALSE(farm.is_watered(tile));
    // Y sigue lista: no se arruina por no regarla.
    farm.advance_day();
    EXPECT_TRUE(strawberry->is_ready(plot().days_growing));
    EXPECT_EQ(percent(), 100u);
}

// El cheat sigue el mismo criterio: no moja lo que no pide agua.
TEST_F(SoilGrowthTest, WaterAllSkipsAReadyCrop) {
    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::GREEN_ONION);

    for (uint8_t day = 0; day < green_onion->days_to_harvest; ++day) {
        live_a_watered_day(*green_onion);
    }
    ASSERT_TRUE(green_onion->is_ready(plot().days_growing));

    farm.water_all();

    EXPECT_EQ(plot().waterings_today, 0u);
    EXPECT_FALSE(farm.is_watered(tile));
}

// El aviso de "pide agua" es para la planta: la tierra arada sin plantar no lo
// pide nunca, por seca que este.
TEST(FarmTest, SnapshotOnlyAsksForWaterOnPlantedTiles) {
    const TilePos tile{3, 5};

    Farm farm;
    farm.till(tile);

    WorldSnapshot snapshot;
    farm.fill_snapshot(snapshot, 0);

    ASSERT_EQ(snapshot.modified_tiles.size(), 1u);
    EXPECT_FALSE(snapshot.modified_tiles[0].is_watered);
    EXPECT_FALSE(snapshot.modified_tiles[0].needs_water);
}

// Y sigue las ventanas del dia, que es lo que no se puede derivar de
// is_watered: la frutilla pide dos veces, una por mitad del dia.
TEST(FarmTest, SnapshotFollowsTheWateringWindows) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    const TilePos tile{3, 5};
    const uint16_t morning = 0;
    const uint16_t afternoon = DAY_LENGTH_MINUTES / 2;

    Farm farm;
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY);

    auto thirst_at = [&farm, &tile](uint16_t minute) {
        WorldSnapshot snapshot;
        farm.fill_snapshot(snapshot, minute);
        return snapshot.modified_tiles.at(0).needs_water;
    };
    auto wet = [&farm, &tile]() {
        WorldSnapshot snapshot;
        farm.fill_snapshot(snapshot, 0);
        return snapshot.modified_tiles.at(0).is_watered;
    };

    // Recien plantada y seca: pide.
    EXPECT_TRUE(thirst_at(morning));

    EXPECT_TRUE(farm.water(tile, morning));
    // Ya tomo el de la mañana: no pide mas hasta la ventana siguiente, aunque
    // la tierra siga mojada. Aca is_watered y needs_water dicen cosas
    // distintas, que es el motivo de que el campo exista.
    EXPECT_FALSE(thirst_at(morning));
    EXPECT_TRUE(wet());
    EXPECT_TRUE(thirst_at(afternoon));

    EXPECT_TRUE(farm.water(tile, afternoon));
    EXPECT_FALSE(thirst_at(afternoon));
}

// Una planta lista no pide agua ni cuando la tierra se seco.
TEST(FarmTest, SnapshotDoesNotAskForWaterOnAReadyCrop) {
    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(pumpkin, nullptr);
    const TilePos tile{3, 5};

    Farm farm;
    farm.till(tile);
    farm.plant(tile, CropType::PUMPKIN);
    for (uint8_t day = 0; day < pumpkin->days_to_harvest; ++day) {
        EXPECT_TRUE(farm.water(tile, 0));
        farm.advance_day();
    }

    WorldSnapshot snapshot;
    farm.fill_snapshot(snapshot, 0);

    ASSERT_EQ(snapshot.modified_tiles.size(), 1u);
    EXPECT_EQ(snapshot.modified_tiles[0].growth_percent, 100u);
    EXPECT_FALSE(snapshot.modified_tiles[0].is_watered);
    EXPECT_FALSE(snapshot.modified_tiles[0].needs_water);
}

// Plantar de nuevo no hereda los dias del cultivo anterior. Todavia no hay
// cosecha, asi que la celda se reusa a mano como va a hacerla.
TEST(SoilTileTest, PlantingResetsTheGrowthOfThePreviousCrop) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);

    SoilTile soil;
    soil.plant(CropType::STRAWBERRY);
    soil.waterings_today = strawberry->waterings_per_day;
    soil.advance_day(strawberry);
    ASSERT_EQ(soil.days_growing, 1u);

    soil.plant(CropType::PUMPKIN);

    EXPECT_EQ(soil.crop, CropType::PUMPKIN);
    EXPECT_EQ(soil.days_growing, 0u);
}

// El cheat cumple la cuota del dia de cada cultivo, no un riego y listo: si
// dejara la cebolla con 1 de 3 riegos, no crecerian todas.
TEST(FarmTest, WaterAllMeetsTheQuotaOfEveryCrop) {
    Farm farm;
    uint16_t x = 0;
    for (const CropData& crop: all_crops()) {
        const TilePos tile{x, 0};
        farm.till(tile);
        farm.plant(tile, crop.type);
        ++x;
    }

    farm.water_all();
    farm.advance_day();

    x = 0;
    for (const CropData& crop: all_crops()) {
        const SoilTile& plot = farm.soil().at(TilePos{x, 0});
        EXPECT_EQ(plot.days_growing, 1u) << "cultivo " << static_cast<int>(crop.type);
        ++x;
    }
}

// Guardar y cargar conserva el crecimiento exacto de los cuatro cultivos: el
// save lleva los dias, que son el estado, y no un derivado con perdida.
TEST(FarmTest, SaveAndRestoreKeepsTheGrowthOfEveryCrop) {
    Farm farm;
    uint16_t x = 0;
    for (const CropData& crop: all_crops()) {
        const TilePos tile{x, 0};
        farm.till(tile);
        farm.plant(tile, crop.type);
        // Dos dias regados: todos los cultivos tardan al menos eso.
        for (int day = 0; day < 2; ++day) {
            for (uint8_t i = 0; i < crop.waterings_per_day; ++i) {
                EXPECT_TRUE(farm.water(tile, static_cast<uint16_t>(i * DAY_LENGTH_MINUTES /
                                                                   crop.waterings_per_day)));
            }
            farm.advance_day();
        }
        ASSERT_EQ(farm.soil().at(tile).days_growing, 2u)
                << "cultivo " << static_cast<int>(crop.type);
        ++x;
    }

    Farm loaded;
    loaded.restore(farm.to_save());

    x = 0;
    for (const CropData& crop: all_crops()) {
        const TilePos tile{x, 0};
        const int type = static_cast<int>(crop.type);
        ASSERT_TRUE(loaded.is_tilled(tile)) << "cultivo " << type;
        EXPECT_EQ(loaded.crop_at(tile), crop.type) << "cultivo " << type;
        EXPECT_EQ(loaded.soil().at(tile).days_growing, 2u) << "cultivo " << type;
        EXPECT_EQ(loaded.soil().at(tile).growth_percent(&crop), crop.growth_percent(2))
                << "cultivo " << type;
        ++x;
    }
}

// Una celda arada sin plantar vuelve sin dias: no hay cultivo que los cuente.
TEST(FarmTest, SaveAndRestoreOfBareSoilHasNoGrowth) {
    const TilePos tile{3, 5};

    Farm farm;
    farm.till(tile);

    Farm loaded;
    loaded.restore(farm.to_save());

    ASSERT_TRUE(loaded.is_tilled(tile));
    EXPECT_EQ(loaded.crop_at(tile), CropType::NONE);
    EXPECT_EQ(loaded.soil().at(tile).days_growing, 0u);
    EXPECT_EQ(loaded.soil().at(tile).growth_percent(nullptr), 0u);
}

TEST(FarmTest, SaveAndRestoreKeepsTheWateringsOfTheDay) {
    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);
    ASSERT_EQ(green_onion->waterings_per_day, 3u);
    const TilePos tile{3, 5};

    Farm farm;
    farm.till(tile);
    farm.plant(tile, CropType::GREEN_ONION);
    for (uint8_t i = 0; i < green_onion->waterings_per_day; ++i) {
        EXPECT_TRUE(farm.water(tile, static_cast<uint16_t>(i * DAY_LENGTH_MINUTES / 3)));
    }
    ASSERT_TRUE(green_onion->was_watered_enough(farm.soil().at(tile).waterings_today));

    Farm loaded;
    loaded.restore(farm.to_save());

    EXPECT_TRUE(loaded.is_watered(tile));
    EXPECT_EQ(loaded.soil().at(tile).waterings_today, green_onion->waterings_per_day);
    EXPECT_TRUE(green_onion->was_watered_enough(loaded.soil().at(tile).waterings_today));

    loaded.advance_day();
    EXPECT_EQ(loaded.soil().at(tile).days_growing, 1u);
}

TEST(FarmTest, SaveAndRestoreKeepsAPartialWatering) {
    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);
    const TilePos tile{3, 5};

    Farm farm;
    farm.till(tile);
    farm.plant(tile, CropType::GREEN_ONION);
    EXPECT_TRUE(farm.water(tile, 0));

    Farm loaded;
    loaded.restore(farm.to_save());

    EXPECT_EQ(loaded.soil().at(tile).waterings_today, 1u);
    EXPECT_FALSE(green_onion->was_watered_enough(loaded.soil().at(tile).waterings_today));

    EXPECT_TRUE(loaded.water(tile, DAY_LENGTH_MINUTES / 3));
    EXPECT_TRUE(loaded.water(tile, 2 * DAY_LENGTH_MINUTES / 3));
    loaded.advance_day();
    EXPECT_EQ(loaded.soil().at(tile).days_growing, 1u);
}

TEST(FarmTest, SnapshotIncludesAnimals) {
    Farm farm;
    ASSERT_TRUE(farm.add_animal(AnimalType::COW, Position(10.0f, 20.0f)));
    ASSERT_TRUE(farm.add_animal(AnimalType::HEN, Position(5.0f, 15.0f)));

    WorldSnapshot snapshot;
    farm.fill_snapshot(snapshot, 0);

    ASSERT_EQ(snapshot.animals.size(), 2u);
    EXPECT_EQ(snapshot.animals[0].animal_id, 1u);
    EXPECT_EQ(snapshot.animals[0].type, AnimalType::COW);
    EXPECT_FLOAT_EQ(snapshot.animals[0].pos_x, 10.0f);
    EXPECT_FLOAT_EQ(snapshot.animals[0].pos_y, 20.0f);
    EXPECT_FALSE(snapshot.animals[0].is_ready);

    EXPECT_EQ(snapshot.animals[1].animal_id, 2u);
    EXPECT_EQ(snapshot.animals[1].type, AnimalType::HEN);
    EXPECT_FLOAT_EQ(snapshot.animals[1].pos_x, 5.0f);
    EXPECT_FLOAT_EQ(snapshot.animals[1].pos_y, 15.0f);
}

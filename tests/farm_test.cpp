#include "game/farm/farm.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "game/farm/crop.h"
#include "game/farm/quality.h"
#include "map/entity_spawn.h"
#include "map/tile.h"
#include "map/zone.h"

namespace {

Zone make_test_barn() {
    Zone barn(2, ZoneType::BARN, 0, 8, 8);

    std::vector<Tile> palette = barn.palette();
    Tile wall = palette.front();
    wall.id = "wall";
    wall.is_solid = true;
    palette.push_back(wall);
    barn.set_palette(palette);

    for (uint16_t x = 0; x < barn.width(); ++x) {
        barn.set_tile(x, 0, TileLayer::BACKGROUND, 1);
        barn.set_tile(x, barn.height() - 1, TileLayer::BACKGROUND, 1);
    }
    for (uint16_t y = 0; y < barn.height(); ++y) {
        barn.set_tile(0, y, TileLayer::BACKGROUND, 1);
        barn.set_tile(barn.width() - 1, y, TileLayer::BACKGROUND, 1);
    }

    EntitySpawn portal;
    portal.kind = EntityKind::PORTAL;
    portal.x = 1.5f;
    portal.y = 1.5f;
    barn.add_entity(portal);
    return barn;
}

}  // namespace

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
    EXPECT_EQ(farm.soil().at(TilePos{3, 5}).crop_type(), CropType::NONE);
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

// La gracia para regar puntual es la primera mitad de la ventana, y es la misma
// fraccion para los cuatro cultivos: la calabaza, que pide agua una vez al dia,
// tiene diez horas; la cebolla, que pide tres veces, tiene tres y veinte.
TEST(CropRulesTest, ThePunctualGraceIsHalfOfEachWindow) {
    for (const CropData& crop: all_crops()) {
        const uint16_t window_length = DAY_LENGTH_MINUTES / crop.waterings_per_day;
        const uint16_t half = window_length / 2;

        for (uint8_t n = 0; n < crop.waterings_per_day; ++n) {
            const uint16_t opens = static_cast<uint16_t>(n * window_length);
            const int riego = static_cast<int>(n);
            // Al abrir la ventana y hasta la mitad, puntual.
            EXPECT_FALSE(crop.is_watering_late(opens, n, 0)) << crop.name << " riego " << riego;
            EXPECT_FALSE(crop.is_watering_late(opens + half - 1, n, 0))
                    << crop.name << " riego " << riego;
            // Pasada la mitad, tarde.
            EXPECT_TRUE(crop.is_watering_late(opens + half, n, 0))
                    << crop.name << " riego " << riego;
        }
    }
}

// Ningun riego puede llegar antes de su ventana: needs_water_at no acepta agua
// adelantada, asi que is_watering_late solo distingue puntual de tarde.
TEST(CropRulesTest, AWateringCanNeverArriveBeforeItsWindow) {
    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);

    const uint16_t window_length = DAY_LENGTH_MINUTES / green_onion->waterings_per_day;
    for (uint8_t n = 1; n < green_onion->waterings_per_day; ++n) {
        const uint16_t opens = static_cast<uint16_t>(n * window_length);
        // Un minuto antes de que abra su ventana, la planta no pide ese riego.
        EXPECT_FALSE(green_onion->needs_water_at(opens - 1, n)) << "riego " << static_cast<int>(n);
    }
}

// Lo que motivo medir contra la media ventana: los cuatro cultivos tienen que
// poder llegar tarde. Con la ventana entera como vara, la calabaza no podia.
TEST(CropRulesTest, EveryCropCanBeWateredLate) {
    for (const CropData& crop: all_crops()) {
        EXPECT_FALSE(crop.is_watering_late(0, 0, 0)) << crop.name;
        EXPECT_TRUE(crop.is_watering_late(DAY_LENGTH_MINUTES, 0, 0)) << crop.name;
    }
}

// Y ningun cultivo puede acumular mas deuda de riego que la cantidad de riegos
// que pide en todo su ciclo: las cuatro escalas quedan comparables, que es lo
// que permite que los umbrales de calidad sean los mismos para todos.
TEST(CropRulesTest, TheWateringDebtOfACycleIsBoundedByItsWaterings) {
    for (const CropData& crop: all_crops()) {
        const int max_debt = crop.waterings_per_day * crop.days_to_harvest;
        EXPECT_LE(max_debt, 8) << crop.name;
        EXPECT_GE(max_debt, 6) << crop.name;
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
    const TilePos custom_pos{12, 7};
    ASSERT_TRUE(farm.add_animal(AnimalType::COW, custom_pos));

    ASSERT_EQ(farm.get_animals().size(), 1u);
    EXPECT_EQ(farm.get_animals()[0].get_position().x, custom_pos.x);
    EXPECT_EQ(farm.get_animals()[0].get_position().y, custom_pos.y);
}

TEST(FarmAnimalsTest, ConfiguredBarnSpawnsAnimalsOnFreeWalkableNonPortalTiles) {
    Zone barn = make_test_barn();
    Farm farm;
    farm.configure_barn_zone(barn);

    for (int cow = 0; cow < 5; ++cow) {
        ASSERT_TRUE(farm.add_animal(AnimalType::COW)) << "vaca " << cow;
    }
    for (int hen = 0; hen < 10; ++hen) {
        ASSERT_TRUE(farm.add_animal(AnimalType::HEN)) << "gallina " << hen;
    }
    EXPECT_FALSE(farm.add_animal(AnimalType::HEN));

    std::vector<TilePos> seen;
    for (const Animal& animal: farm.get_animals()) {
        const TilePos pos = animal.get_position();
        EXPECT_EQ(animal.get_zone_id(), barn.id());
        EXPECT_FALSE(barn.is_solid_at(pos.x, pos.y));
        EXPECT_FALSE(barn.is_occupied_at(pos.x, pos.y));
        EXPECT_EQ(barn.find_entity_at(EntityKind::PORTAL, pos.x, pos.y), nullptr);

        for (const TilePos& previous: seen) {
            EXPECT_NE(pos, previous) << "dos animales en la misma celda";
        }
        seen.push_back(pos);
    }
    EXPECT_EQ(seen.size(), 15u);
}

TEST(FarmAnimalsTest, ConfiguredBarnRejectsInvalidExplicitPositions) {
    Zone barn = make_test_barn();
    Farm farm;
    farm.configure_barn_zone(barn);

    EXPECT_FALSE(farm.add_animal(AnimalType::COW, TilePos{0, 0}));
    EXPECT_FALSE(farm.add_animal(AnimalType::COW, TilePos{1, 1}));
    EXPECT_FALSE(farm.add_animal(AnimalType::COW, TilePos{99, 99}));

    ASSERT_TRUE(farm.add_animal(AnimalType::COW, TilePos{2, 2}));
    EXPECT_FALSE(farm.add_animal(AnimalType::COW, TilePos{2, 2}));
}

TEST(FarmAnimalsTest, RestoreSkipsInvalidAndDuplicateAnimalsInConfiguredBarn) {
    Zone barn = make_test_barn();
    Farm farm;
    farm.configure_barn_zone(barn);

    farm.restore_animals({
            AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, barn.id()},
            AnimalSave{AnimalType::COW, 2, 8.0f, 7.0f, 0},
            AnimalSave{AnimalType::COW, 2, 0.0f, 0.0f, barn.id()},
            AnimalSave{AnimalType::COW, 2, 2.0f, 2.0f, barn.id()},
    });

    ASSERT_EQ(farm.get_animals().size(), 1u);
    EXPECT_EQ(farm.get_animals()[0].get_position(), (TilePos{2, 2}));
    EXPECT_EQ(farm.get_animals()[0].get_zone_id(), barn.id());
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

    const Crop& crop() const { return plot().get_crop().value(); }

    // El progreso que viaja en el snapshot.
    uint8_t percent() const { return plot().growth_percent(); }
};

// Recien plantada no tiene ni dias ni fase: el conteo arranca de cero.
TEST_F(SoilGrowthTest, APlantedTileStartsFromScratch) {
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    EXPECT_EQ(plot().crop_type(), CropType::STRAWBERRY);
    EXPECT_EQ(crop().get_days_growing(), 0u);
    EXPECT_EQ(percent(), 0u);
    EXPECT_FALSE(plot().is_watered());
}

// El dia que la planta tomo el agua que pedia, crece.
TEST_F(SoilGrowthTest, AWateredDayGrowsThePlant) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    live_a_watered_day(*strawberry);

    EXPECT_EQ(crop().get_days_growing(), 1u);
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
    farm.plant(tile, CropType::STRAWBERRY, 0);

    // Uno de los dos riegos del dia.
    EXPECT_TRUE(farm.water(tile, window_start(*strawberry, 0)));
    farm.advance_day();

    EXPECT_EQ(crop().get_days_growing(), 0u);
    EXPECT_EQ(percent(), 0u);
    EXPECT_EQ(plot().crop_type(), CropType::STRAWBERRY);
}

// La papa es la unica que crece con un riego de dos.
TEST_F(SoilGrowthTest, ThePotatoGrowsWithOneWateringOutOfTwo) {
    const CropData* potato = crop_data(CropType::POTATO);
    ASSERT_NE(potato, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::POTATO, 0);

    EXPECT_TRUE(farm.water(tile, window_start(*potato, 0)));
    farm.advance_day();

    EXPECT_EQ(crop().get_days_growing(), 1u);
}

// La tierra se seca de noche: los riegos se cuentan por dia.
TEST_F(SoilGrowthTest, TheSoilDriesAtTheEndOfTheDay) {
    farm.till(tile);
    EXPECT_TRUE(farm.water(tile, 0));
    ASSERT_TRUE(farm.is_watered(tile));

    farm.advance_day();

    EXPECT_FALSE(farm.is_watered(tile));
    EXPECT_EQ(plot().get_waterings_today(), 0u);
    // Y al dia siguiente vuelve a aceptar agua.
    EXPECT_TRUE(farm.water(tile, 0));
}

// Regar dos veces en la misma ventana no suma: el agua de mas no sirve.
TEST_F(SoilGrowthTest, WateringTwiceInTheSameWindowDoesNothing) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    EXPECT_TRUE(farm.water(tile, 0));
    EXPECT_FALSE(farm.water(tile, 1));

    EXPECT_EQ(plot().get_waterings_today(), 1u);
}

// Pero cada ventana pide su propio riego: el que riega a la mañana tiene que
// volver a la tarde.
TEST_F(SoilGrowthTest, EveryWindowAsksForItsOwnWatering) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    EXPECT_TRUE(farm.water(tile, window_start(*strawberry, 0)));
    EXPECT_TRUE(farm.water(tile, window_start(*strawberry, 1)));
    // Cumplida la cuota del dia no acepta mas.
    EXPECT_FALSE(farm.water(tile, DAY_LENGTH_MINUTES));

    EXPECT_EQ(plot().get_waterings_today(), 2u);
}

// La tierra arada sin plantar no tiene ventanas que cumplir: se moja de un
// riego y el segundo no hace nada.
TEST_F(SoilGrowthTest, BareSoilTakesASingleWatering) {
    farm.till(tile);

    EXPECT_TRUE(farm.water(tile, 0));
    EXPECT_FALSE(farm.water(tile, DAY_LENGTH_MINUTES / 2));

    EXPECT_TRUE(farm.is_watered(tile));
    EXPECT_EQ(plot().get_waterings_today(), 1u);
}

// El recorrido completo: la frutilla llega a la ultima fase el dia que dice el
// enunciado, ni antes ni despues.
TEST_F(SoilGrowthTest, TheCropIsReadyAfterItsDays) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    for (uint8_t day = 1; day < strawberry->days_to_harvest; ++day) {
        live_a_watered_day(*strawberry);
        EXPECT_FALSE(plot().is_ready()) << "dia " << static_cast<int>(day);
        EXPECT_LT(percent(), 100u) << "dia " << static_cast<int>(day);
    }

    live_a_watered_day(*strawberry);

    EXPECT_TRUE(plot().is_ready());
    EXPECT_EQ(percent(), 100u);
}

// Una planta lista deja de contar dias. Si siguiera contando, el uint8_t se
// desbordaria y la calabaza sin cosechar volveria a la fase 0.
TEST_F(SoilGrowthTest, AReadyCropStopsCountingDays) {
    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(pumpkin, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::PUMPKIN, 0);

    // Hasta estar lista se riega normalmente.
    for (uint8_t day = 0; day < pumpkin->days_to_harvest; ++day) {
        live_a_watered_day(*pumpkin);
    }
    ASSERT_TRUE(plot().is_ready());

    // Y despues, bastante mas de 255 dias esperando que la cosechen: con el
    // contador suelto daria la vuelta y volveria a recien plantada. Ya no toma
    // agua, asi que los dias pasan sin riego.
    for (int day = 0; day < 300; ++day) {
        EXPECT_FALSE(farm.water(tile, 0)) << "dia " << day;
        farm.advance_day();
    }

    EXPECT_EQ(crop().get_days_growing(), pumpkin->days_to_harvest);
    EXPECT_EQ(percent(), 100u);
}

// Una planta lista no toma mas agua: no la hacia crecer y cobraba energia.
TEST_F(SoilGrowthTest, AReadyCropDoesNotTakeWater) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    for (uint8_t day = 0; day < strawberry->days_to_harvest; ++day) {
        live_a_watered_day(*strawberry);
    }
    ASSERT_TRUE(plot().is_ready());

    // Ni a la mañana ni en ninguna otra ventana del dia.
    EXPECT_FALSE(farm.water(tile, 0));
    EXPECT_FALSE(farm.water(tile, DAY_LENGTH_MINUTES / 2));
    EXPECT_FALSE(farm.water(tile, DAY_LENGTH_MINUTES));

    EXPECT_EQ(plot().get_waterings_today(), 0u);
    EXPECT_FALSE(farm.is_watered(tile));
    // Y sigue lista: no se arruina por no regarla.
    farm.advance_day();
    EXPECT_TRUE(plot().is_ready());
    EXPECT_EQ(percent(), 100u);
}

// El cheat sigue el mismo criterio: no moja lo que no pide agua.
TEST_F(SoilGrowthTest, WaterAllSkipsAReadyCrop) {
    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::GREEN_ONION, 0);

    for (uint8_t day = 0; day < green_onion->days_to_harvest; ++day) {
        live_a_watered_day(*green_onion);
    }
    ASSERT_TRUE(plot().is_ready());

    farm.water_all();

    EXPECT_EQ(plot().get_waterings_today(), 0u);
    EXPECT_FALSE(farm.is_watered(tile));
}

// --- Deuda de cuidado acumulada en la celda ---
//
// El enunciado hace depender la calidad del producto de que tan rapido se rego
// la planta cuando lo pedia y de que tan rapido se cosecho una vez lista. La
// celda guarda las dos deudas; la calidad se deriva de ahi al cosechar.

// Regar cada ventana dentro de su propia ventana no deja deuda: es el cuidado
// impecable, y el dia en que la planta queda lista todavia no cuenta atraso.
TEST_F(SoilGrowthTest, PunctualWateringLeavesNoDebt) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    for (uint8_t day = 0; day < strawberry->days_to_harvest; ++day) {
        live_a_watered_day(*strawberry);
    }

    ASSERT_TRUE(plot().is_ready());
    EXPECT_EQ(crop().get_late_waterings(), 0u);
    EXPECT_EQ(crop().get_days_ready(), 0u);
}

// El riego que llega en una ventana posterior a la que viene a servir paga la
// diferencia. La frutilla pide dos: si el primero llega a la tarde, llego una
// ventana tarde.
TEST_F(SoilGrowthTest, ALateWateringPaysTheWindowsItMissed) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    // Los dos riegos del dia, los dos en la segunda ventana.
    const uint16_t afternoon = window_start(*strawberry, 1);
    EXPECT_TRUE(farm.water(tile, afternoon));
    EXPECT_TRUE(farm.water(tile, afternoon));

    EXPECT_EQ(crop().get_late_waterings(), 1u);

    // El dia cierra habiendo cumplido la cuota: crecio igual, pero con deuda.
    farm.advance_day();

    EXPECT_EQ(crop().get_days_growing(), 1u);
    EXPECT_EQ(crop().get_late_waterings(), 1u);
}

// La deuda se acumula riego por riego: la cebolla pide tres y los tres llegaron
// en la ultima ventana. Cada riego que no llega en su segmento cuenta uno, y de
// los tres solo el ultimo cae en el segmento que le tocaba.
TEST_F(SoilGrowthTest, TheDebtAddsUpWateringByWatering) {
    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);
    ASSERT_EQ(green_onion->waterings_per_day, 3u);
    farm.till(tile);
    farm.plant(tile, CropType::GREEN_ONION, 0);

    const uint16_t last_window = window_start(*green_onion, 2);
    for (uint8_t i = 0; i < green_onion->waterings_per_day; ++i) {
        EXPECT_TRUE(farm.water(tile, last_window)) << "riego " << static_cast<int>(i);
    }

    EXPECT_EQ(crop().get_late_waterings(), 2u);
}

// La papa crece con un riego de dos, pero el que falto se le cobra: la
// tolerancia la salva del dia perdido, no de la deuda.
TEST_F(SoilGrowthTest, ThePotatoPaysForTheWateringItSkipped) {
    const CropData* potato = crop_data(CropType::POTATO);
    ASSERT_NE(potato, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::POTATO, 0);

    // Un solo riego, y puntual: en el momento de regar no hay atraso.
    EXPECT_TRUE(farm.water(tile, window_start(*potato, 0)));
    EXPECT_EQ(crop().get_late_waterings(), 0u);

    // El cierre del dia es el que cobra el riego que nunca llego.
    farm.advance_day();

    EXPECT_EQ(crop().get_days_growing(), 1u);
    EXPECT_EQ(crop().get_late_waterings(), 1u);
}

// La tierra arada sin plantar no acumula deuda: no hay planta cuya calidad
// medir, y sin fila de la tabla water() no toca los contadores.
TEST_F(SoilGrowthTest, BareSoilAccumulatesNoDebt) {
    farm.till(tile);

    EXPECT_TRUE(farm.water(tile, DAY_LENGTH_MINUTES));
    farm.advance_day();

    EXPECT_FALSE(plot().has_crop());
    EXPECT_EQ(plot().product_quality(quality::LUCK_CHANCE), Quality::BASE);
}

// El cheat de riego cumple la cuota sin pasar por water(), asi que riega
// perfecto por definicion y no deja deuda.
TEST_F(SoilGrowthTest, WaterAllLeavesNoDebt) {
    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::GREEN_ONION, 0);

    farm.water_all();
    farm.advance_day();

    EXPECT_EQ(crop().get_days_growing(), 1u);
    EXPECT_EQ(crop().get_late_waterings(), 0u);
}

// La calabaza pide un solo riego por dia, asi que tiene una sola ventana de 20
// horas. Por eso la puntualidad se mide en segmentos fijos del dia y no en
// ventanas de riego: con ventanas, el unico indice posible era el 0 y la
// calabaza no podia llegar tarde nunca, quedando fuera de uno de los tres
// factores de calidad que pide el enunciado.
TEST_F(SoilGrowthTest, ThePumpkinCanBeWateredLate) {
    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(pumpkin, nullptr);
    ASSERT_EQ(pumpkin->waterings_per_day, 1u);
    farm.till(tile);
    farm.plant(tile, CropType::PUMPKIN, 0);

    // El ultimo minuto del dia: el riego mas tardio que se puede dar.
    EXPECT_TRUE(farm.water(tile, DAY_LENGTH_MINUTES));
    farm.advance_day();

    EXPECT_EQ(crop().get_days_growing(), 1u);
    EXPECT_EQ(crop().get_late_waterings(), 1u);
}

// Y regada en el primer segmento del dia no debe nada, que es la otra mitad de
// lo mismo: ahora la calidad de la calabaza si depende de cuando se la riega.
TEST_F(SoilGrowthTest, ThePumpkinWateredEarlyOwesNothing) {
    farm.till(tile);
    farm.plant(tile, CropType::PUMPKIN, 0);

    EXPECT_TRUE(farm.water(tile, 0));
    farm.advance_day();

    EXPECT_EQ(crop().get_days_growing(), 1u);
    EXPECT_EQ(crop().get_late_waterings(), 0u);
}

// Los dias que la planta pasa lista sin que nadie la coseche se cuentan. El dia
// en que queda lista no: recien cierra el dia, nadie pudo levantarla.
TEST_F(SoilGrowthTest, AReadyCropCountsTheDaysNobodyHarvestsIt) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    for (uint8_t day = 0; day < strawberry->days_to_harvest; ++day) {
        live_a_watered_day(*strawberry);
    }
    ASSERT_TRUE(plot().is_ready());
    EXPECT_EQ(crop().get_days_ready(), 0u);

    farm.advance_day();
    EXPECT_EQ(crop().get_days_ready(), 1u);

    farm.advance_day();
    EXPECT_EQ(crop().get_days_ready(), 2u);
}

// El contador satura en vez de dar la vuelta: si desbordara, la calabaza
// olvidada 256 dias saldria con la calidad de una cosechada a tiempo.
TEST_F(SoilGrowthTest, TheReadyDaysSaturateInsteadOfWrapping) {
    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(pumpkin, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::PUMPKIN, 0);

    for (uint8_t day = 0; day < pumpkin->days_to_harvest; ++day) {
        live_a_watered_day(*pumpkin);
    }
    ASSERT_TRUE(plot().is_ready());

    for (int day = 0; day < 300; ++day) {
        farm.advance_day();
    }

    EXPECT_EQ(crop().get_days_ready(), 255u);
}

// La cosecha cierra el ciclo: la frutilla que rebrota arranca sin la deuda de
// la fruta anterior, porque su calidad depende de como la cuiden ahora.
TEST_F(SoilGrowthTest, HarvestClearsTheDebtOfTheCycle) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    ASSERT_NE(strawberry->regrow_days, 0u);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    // Un ciclo mal cuidado: los dos riegos de cada dia, siempre a la tarde.
    const uint16_t afternoon = window_start(*strawberry, 1);
    for (uint8_t day = 0; day < strawberry->days_to_harvest; ++day) {
        EXPECT_TRUE(farm.water(tile, afternoon)) << "dia " << static_cast<int>(day);
        EXPECT_TRUE(farm.water(tile, afternoon)) << "dia " << static_cast<int>(day);
        farm.advance_day();
    }
    // Y un dia mas lista sin que nadie la levante.
    farm.advance_day();
    ASSERT_GT(crop().get_late_waterings(), 0u);
    ASSERT_GT(crop().get_days_ready(), 0u);

    farm.harvest(tile);

    // Quedo lista para rebrotar, y sin deuda.
    EXPECT_EQ(plot().crop_type(), CropType::STRAWBERRY);
    EXPECT_EQ(crop().get_days_growing(),
              static_cast<uint8_t>(strawberry->days_to_harvest - strawberry->regrow_days));
    EXPECT_EQ(crop().get_late_waterings(), 0u);
    EXPECT_EQ(crop().get_days_ready(), 0u);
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
    farm.plant(tile, CropType::STRAWBERRY, 0);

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
    farm.plant(tile, CropType::PUMPKIN, 0);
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
    SoilTile soil;
    soil.plant(CropType::STRAWBERRY, 0);
    soil.water_fully();
    soil.advance_day();
    ASSERT_TRUE(soil.get_crop().has_value());
    ASSERT_EQ(soil.get_crop()->get_days_growing(), 1u);

    soil.plant(CropType::PUMPKIN, 0);

    EXPECT_EQ(soil.crop_type(), CropType::PUMPKIN);
    ASSERT_TRUE(soil.get_crop().has_value());
    EXPECT_EQ(soil.get_crop()->get_days_growing(), 0u);
}

// Plantar tampoco hereda la deuda de cuidado: la celda que se reusa arranca de
// cero, asi la calidad del cultivo nuevo no paga por el anterior.
TEST(SoilTileTest, PlantingClearsTheDebtOfThePreviousCrop) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    SoilTile soil(Crop(*strawberry, CropProgress{0, 7, 3}), 0);

    soil.plant(CropType::PUMPKIN, 0);

    ASSERT_TRUE(soil.get_crop().has_value());
    EXPECT_EQ(soil.get_crop()->get_late_waterings(), 0u);
    EXPECT_EQ(soil.get_crop()->get_days_ready(), 0u);
}

// Plantar sobre tierra ya regada conserva el riego del dia.
TEST(SoilTileTest, PlantingOnWateredSoilPreservesWatering) {
    SoilTile soil;
    ASSERT_TRUE(soil.water(0));
    ASSERT_EQ(soil.get_waterings_today(), 1u);

    soil.plant(CropType::PUMPKIN, 0);

    EXPECT_EQ(soil.crop_type(), CropType::PUMPKIN);
    EXPECT_EQ(soil.get_waterings_today(), 1u);
    EXPECT_TRUE(soil.advance_day());
    ASSERT_TRUE(soil.get_crop().has_value());
    EXPECT_EQ(soil.get_crop()->get_days_growing(), 1u);
}

// Plantar o restaurar un cultivo invalido deja la celda como tierra arada vacia (sin lanzar).
TEST(SoilTileTest, InvalidCropPlantAndFromSaveLeaveBareSoil) {
    SoilTile soil;
    soil.plant(CropType::NONE, 0);
    EXPECT_FALSE(soil.has_crop());
    EXPECT_EQ(soil.crop_type(), CropType::NONE);

    FarmTileSave invalid_save;
    invalid_save.crop = static_cast<CropType>(99);
    invalid_save.waterings_today = 1;
    const SoilTile restored = SoilTile::from_save(invalid_save);
    EXPECT_FALSE(restored.has_crop());
    EXPECT_EQ(restored.crop_type(), CropType::NONE);
    EXPECT_EQ(restored.get_waterings_today(), 1u);
}

TEST(SoilTileTest, WaterFullyWatersBareSoilAndSkipsReadyCrop) {
    SoilTile bare;
    bare.water_fully();
    EXPECT_TRUE(bare.is_watered());
    EXPECT_EQ(bare.get_waterings_today(), 1u);

    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(pumpkin, nullptr);
    SoilTile ready(Crop(*pumpkin, CropProgress{pumpkin->days_to_harvest, 0, 0}), 0);
    ready.water_fully();
    EXPECT_FALSE(ready.is_watered());
    EXPECT_EQ(ready.get_waterings_today(), 0u);
}

// --- Tests directos de la clase Crop ---

// El riego que no llego se cobra haya crecido o no la planta.
TEST(CropTest, MissingWateringsAreChargedWhetherOrNotTheCropGrows) {
    const CropData* potato = crop_data(CropType::POTATO);
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(potato, nullptr);
    ASSERT_NE(strawberry, nullptr);

    // La papa tolera saltear un riego: crece y paga 1 de deuda.
    Crop p(*potato, CropProgress{});
    EXPECT_TRUE(p.advance_day(1));
    EXPECT_EQ(p.get_days_growing(), 1u);
    EXPECT_EQ(p.get_late_waterings(), 1u);

    // La frutilla no crece con 1 de 2 riegos, y paga igual el que falto.
    Crop s(*strawberry, CropProgress{});
    EXPECT_FALSE(s.advance_day(1));
    EXPECT_EQ(s.get_days_growing(), 0u);
    EXPECT_EQ(s.get_late_waterings(), 1u);
}

// No regar nunca puede salir mas barato que regar tarde: si no, al que se le
// paso la hora le convendria dejar la planta seca y esperar a mañana.
TEST(CropTest, ADryDayIsNeverCheaperThanALateOne) {
    for (const CropData& data: all_crops()) {
        Crop dry(data, CropProgress{});
        dry.advance_day(0);

        Crop late(data, CropProgress{});
        for (uint8_t i = 0; i < data.waterings_per_day; ++i) {
            late.on_watered(DAY_LENGTH_MINUTES, i);
        }
        late.advance_day(data.waterings_per_day);

        ASSERT_GT(late.get_late_waterings(), 0u) << data.name;
        EXPECT_GE(dry.get_late_waterings(), late.get_late_waterings()) << data.name;
    }
}

// Plantada a las 6:00, el dia de plantado se mide como cualquier otro.
TEST(CropTest, PlantedAtDawnTheFirstDayIsMeasuredInFull) {
    for (const CropData& data: all_crops()) {
        Crop late(data, 0);
        for (uint8_t i = 0; i < data.waterings_per_day; ++i) {
            late.on_watered(DAY_LENGTH_MINUTES, i);
        }
        late.advance_day(data.waterings_per_day);
        EXPECT_EQ(late.get_late_waterings(), data.waterings_per_day) << data.name;

        Crop dry(data, 0);
        dry.advance_day(0);
        EXPECT_EQ(dry.get_late_waterings(), data.waterings_per_day) << data.name;
    }
}

// Plantada tarde y regada en el acto no debe nada: los riegos se cuentan desde
// que existe la planta, no desde que abrio la ventana.
TEST(CropTest, WateringRightAfterPlantingIsNeverLate) {
    for (const CropData& data: all_crops()) {
        for (uint16_t planted_at = 0; planted_at < DAY_LENGTH_MINUTES; ++planted_at) {
            Crop crop(data, planted_at);
            uint8_t given = 0;
            while (crop.needs_water(planted_at, given)) {
                crop.on_watered(planted_at, given);
                ++given;
            }
            ASSERT_GT(given, 0u) << data.name << " minuto " << planted_at;
            ASSERT_EQ(crop.get_late_waterings(), 0u) << data.name << " minuto " << planted_at;
        }
    }
}

// Media ventana despues de plantarla, el riego ya es tarde.
TEST(CropTest, TheFirstWateringIsLateHalfAWindowAfterPlanting) {
    for (const CropData& data: all_crops()) {
        const uint16_t half = DAY_LENGTH_MINUTES / data.waterings_per_day / 2;
        const uint16_t planted_at = 100;

        Crop in_time(data, planted_at);
        in_time.on_watered(static_cast<uint16_t>(planted_at + half - 1), 0);
        EXPECT_EQ(in_time.get_late_waterings(), 0u) << data.name;

        Crop late(data, planted_at);
        late.on_watered(static_cast<uint16_t>(planted_at + half), 0);
        EXPECT_EQ(late.get_late_waterings(), 1u) << data.name;
    }
}

// Si no quedaba media ventana de dia, no regarla no se cobra: no hubo tiempo.
TEST(CropTest, PlantedTooLateTheFirstDayOwesNothing) {
    for (const CropData& data: all_crops()) {
        const uint16_t half = DAY_LENGTH_MINUTES / data.waterings_per_day / 2;

        Crop no_time(data, static_cast<uint16_t>(DAY_LENGTH_MINUTES - half + 1));
        no_time.advance_day(0);
        EXPECT_EQ(no_time.get_late_waterings(), 0u) << data.name;

        Crop just_in_time(data, static_cast<uint16_t>(DAY_LENGTH_MINUTES - half));
        just_in_time.advance_day(0);
        EXPECT_EQ(just_in_time.get_late_waterings(), data.waterings_per_day) << data.name;
    }
}

// La hora de plantado solo vale el primer dia: despues las ventanas arrancan a
// las 6:00 como siempre.
TEST(CropTest, ThePlantingTimeOnlyCountsTheFirstDay) {
    for (const CropData& data: all_crops()) {
        Crop crop(data, DAY_LENGTH_MINUTES - 1);
        crop.advance_day(0);
        ASSERT_EQ(crop.get_late_waterings(), 0u) << data.name;

        crop.advance_day(0);
        EXPECT_EQ(crop.get_late_waterings(), data.waterings_per_day) << data.name;
    }
}

// La hora llega hasta el cultivo: plantada a la noche y regada en el acto, la
// celda de la granja no debe nada.
TEST_F(SoilGrowthTest, PlantingLateThroughTheFarmOwesNothingWhenWateredAtOnce) {
    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(pumpkin, nullptr);
    const uint16_t night = 1000;
    farm.till(tile);
    farm.plant(tile, CropType::PUMPKIN, night);

    EXPECT_TRUE(farm.water(tile, night));
    farm.advance_day();

    EXPECT_EQ(crop().get_days_growing(), 1u);
    EXPECT_EQ(crop().get_late_waterings(), 0u);
}

// Lista, la planta ya no pide agua: los dias que espera se cuentan aparte.
TEST(CropTest, AReadyCropOwesNoWaterings) {
    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(pumpkin, nullptr);

    Crop p(*pumpkin, CropProgress{pumpkin->days_to_harvest, 0, 0});
    EXPECT_FALSE(p.advance_day(0));
    EXPECT_EQ(p.get_late_waterings(), 0u);
    EXPECT_EQ(p.get_days_ready(), 1u);
}

TEST(CropTest, HarvestRegrowsStrawberryAndClearsOneShotCrops) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    const CropData* pumpkin = crop_data(CropType::PUMPKIN);
    ASSERT_NE(strawberry, nullptr);
    ASSERT_NE(pumpkin, nullptr);

    Crop s(*strawberry, CropProgress{strawberry->days_to_harvest, 2, 1});
    EXPECT_TRUE(s.harvest());
    EXPECT_EQ(s.get_days_growing(),
              static_cast<uint8_t>(strawberry->days_to_harvest - strawberry->regrow_days));
    EXPECT_EQ(s.get_late_waterings(), 0u);
    EXPECT_EQ(s.get_days_ready(), 0u);

    Crop p(*pumpkin, CropProgress{pumpkin->days_to_harvest, 1, 2});
    EXPECT_FALSE(p.harvest());
    EXPECT_EQ(p.get_late_waterings(), 0u);
    EXPECT_EQ(p.get_days_ready(), 0u);
}

// --- La calidad del producto, derivada de las dos deudas ---

// product_quality no guarda nada: es la regla aplicada a los dos campos de la
// celda, igual que growth_percent sobre days_growing.
TEST(SoilTileTest, ProductQualityIsAViewOfTheTwoDebts) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    const SoilTile soil(Crop(*strawberry, CropProgress{0, 1, 2}), 0);

    const uint8_t unlucky = quality::LUCK_CHANCE;
    EXPECT_EQ(soil.product_quality(unlucky), quality::from_debt(3, unlucky));
    // Y la tirada solo entra por parametro: la celda no la conoce.
    EXPECT_EQ(soil.product_quality(0), quality::next_level(soil.product_quality(unlucky)));
}

// El ciclo bien cuidado de punta a punta: riego puntual todos los dias y
// cosecha el dia que quedo lista. Sin suerte llega a increible.
TEST_F(SoilGrowthTest, AnImpeccableCycleYieldsAmazing) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    for (uint8_t day = 0; day < strawberry->days_to_harvest; ++day) {
        live_a_watered_day(*strawberry);
    }
    ASSERT_TRUE(plot().is_ready());

    EXPECT_EQ(plot().product_quality(quality::LUCK_CHANCE), Quality::AMAZING);
    // Y con suerte, la perfecta: es el unico camino al x8.
    EXPECT_EQ(plot().product_quality(0), Quality::PERFECT);
}

// El ciclo descuidado: los dos riegos de cada dia siempre a la tarde, y despues
// la planta abandonada varios dias sin cosechar. Toca fondo.
TEST_F(SoilGrowthTest, ASloppyCycleYieldsBase) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);

    const uint16_t afternoon = window_start(*strawberry, 1);
    for (uint8_t day = 0; day < strawberry->days_to_harvest; ++day) {
        EXPECT_TRUE(farm.water(tile, afternoon)) << "dia " << static_cast<int>(day);
        EXPECT_TRUE(farm.water(tile, afternoon)) << "dia " << static_cast<int>(day);
        farm.advance_day();
    }
    // Tres dias lista sin que nadie la levante.
    for (int day = 0; day < 3; ++day) {
        farm.advance_day();
    }

    ASSERT_EQ(crop().get_late_waterings(), strawberry->days_to_harvest);
    ASSERT_EQ(crop().get_days_ready(), 3u);
    // Ni la suerte la salva de tan abajo.
    EXPECT_EQ(plot().product_quality(quality::LUCK_CHANCE), Quality::BASE);
    EXPECT_EQ(plot().product_quality(0), Quality::GOOD);
}

// El cheat cumple la cuota del dia de cada cultivo, no un riego y listo: si
// dejara la cebolla con 1 de 3 riegos, no crecerian todas.
TEST(FarmTest, WaterAllMeetsTheQuotaOfEveryCrop) {
    Farm farm;
    uint16_t x = 0;
    for (const CropData& crop: all_crops()) {
        const TilePos tile{x, 0};
        farm.till(tile);
        farm.plant(tile, crop.type, 0);
        ++x;
    }

    farm.water_all();
    farm.advance_day();

    x = 0;
    for (const CropData& crop: all_crops()) {
        const SoilTile& plot = farm.soil().at(TilePos{x, 0});
        ASSERT_TRUE(plot.get_crop().has_value());
        EXPECT_EQ(plot.get_crop()->get_days_growing(), 1u)
                << "cultivo " << static_cast<int>(crop.type);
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
        farm.plant(tile, crop.type, 0);
        // Dos dias regados: todos los cultivos tardan al menos eso.
        for (int day = 0; day < 2; ++day) {
            for (uint8_t i = 0; i < crop.waterings_per_day; ++i) {
                EXPECT_TRUE(farm.water(tile, static_cast<uint16_t>(i * DAY_LENGTH_MINUTES /
                                                                   crop.waterings_per_day)));
            }
            farm.advance_day();
        }
        ASSERT_TRUE(farm.soil().at(tile).get_crop().has_value());
        ASSERT_EQ(farm.soil().at(tile).get_crop()->get_days_growing(), 2u)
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
        ASSERT_TRUE(loaded.soil().at(tile).get_crop().has_value());
        EXPECT_EQ(loaded.soil().at(tile).get_crop()->get_days_growing(), 2u) << "cultivo " << type;
        EXPECT_EQ(loaded.soil().at(tile).growth_percent(), crop.growth_percent(2))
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
    EXPECT_FALSE(loaded.soil().at(tile).has_crop());
    EXPECT_EQ(loaded.soil().at(tile).growth_percent(), 0u);
}

TEST(FarmTest, SaveAndRestoreKeepsTheWateringsOfTheDay) {
    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);
    ASSERT_EQ(green_onion->waterings_per_day, 3u);
    const TilePos tile{3, 5};

    Farm farm;
    farm.till(tile);
    farm.plant(tile, CropType::GREEN_ONION, 0);
    for (uint8_t i = 0; i < green_onion->waterings_per_day; ++i) {
        EXPECT_TRUE(farm.water(tile, static_cast<uint16_t>(i * DAY_LENGTH_MINUTES / 3)));
    }
    ASSERT_TRUE(green_onion->was_watered_enough(farm.soil().at(tile).get_waterings_today()));

    Farm loaded;
    loaded.restore(farm.to_save());

    EXPECT_TRUE(loaded.is_watered(tile));
    EXPECT_EQ(loaded.soil().at(tile).get_waterings_today(), green_onion->waterings_per_day);
    EXPECT_TRUE(green_onion->was_watered_enough(loaded.soil().at(tile).get_waterings_today()));

    loaded.advance_day();
    ASSERT_TRUE(loaded.soil().at(tile).get_crop().has_value());
    EXPECT_EQ(loaded.soil().at(tile).get_crop()->get_days_growing(), 1u);
}

// Las deudas de cuidado cruzan el save: si se perdieran, guardar y recargar
// convertiria una planta mal cuidada en una impecable y la calidad saldria
// increible. Un save/load no puede ser un lavadero de calidad.
TEST(FarmTest, SaveAndRestoreKeepsTheCareDebt) {
    const CropData* strawberry = crop_data(CropType::STRAWBERRY);
    ASSERT_NE(strawberry, nullptr);
    const TilePos tile{3, 5};

    Farm farm;
    farm.till(tile);
    farm.plant(tile, CropType::STRAWBERRY, 0);
    // Los dos riegos de cada dia a la tarde, y despues abandonada dos dias.
    const uint16_t afternoon = static_cast<uint16_t>(DAY_LENGTH_MINUTES / 2);
    for (uint8_t day = 0; day < strawberry->days_to_harvest; ++day) {
        EXPECT_TRUE(farm.water(tile, afternoon)) << "dia " << static_cast<int>(day);
        EXPECT_TRUE(farm.water(tile, afternoon)) << "dia " << static_cast<int>(day);
        farm.advance_day();
    }
    farm.advance_day();
    farm.advance_day();
    const SoilTile& original = farm.soil().at(tile);
    ASSERT_TRUE(original.get_crop().has_value());
    ASSERT_EQ(original.get_crop()->get_late_waterings(), strawberry->days_to_harvest);
    ASSERT_EQ(original.get_crop()->get_days_ready(), 2u);

    Farm loaded;
    loaded.restore(farm.to_save());

    const SoilTile& restored = loaded.soil().at(tile);
    ASSERT_TRUE(restored.get_crop().has_value());
    EXPECT_EQ(restored.get_crop()->get_late_waterings(), original.get_crop()->get_late_waterings());
    EXPECT_EQ(restored.get_crop()->get_days_ready(), original.get_crop()->get_days_ready());
    // Y la calidad derivada sigue siendo la misma, que es lo que importa.
    EXPECT_EQ(loaded.product_quality_at(tile, quality::LUCK_CHANCE),
              farm.product_quality_at(tile, quality::LUCK_CHANCE));
    EXPECT_EQ(loaded.product_quality_at(tile, quality::LUCK_CHANCE), Quality::BASE);
}

// La tierra recien arada no trae deuda de ningun lado.
TEST(FarmTest, SaveAndRestoreOfBareSoilHasNoCareDebt) {
    const TilePos tile{3, 5};

    Farm farm;
    farm.till(tile);

    Farm loaded;
    loaded.restore(farm.to_save());

    EXPECT_FALSE(loaded.soil().at(tile).has_crop());
    EXPECT_EQ(loaded.product_quality_at(tile, quality::LUCK_CHANCE), Quality::BASE);
}

TEST(FarmTest, SaveAndRestoreKeepsAPartialWatering) {
    const CropData* green_onion = crop_data(CropType::GREEN_ONION);
    ASSERT_NE(green_onion, nullptr);
    const TilePos tile{3, 5};

    Farm farm;
    farm.till(tile);
    farm.plant(tile, CropType::GREEN_ONION, 0);
    EXPECT_TRUE(farm.water(tile, 0));

    Farm loaded;
    loaded.restore(farm.to_save());

    EXPECT_EQ(loaded.soil().at(tile).get_waterings_today(), 1u);
    EXPECT_FALSE(green_onion->was_watered_enough(loaded.soil().at(tile).get_waterings_today()));

    EXPECT_TRUE(loaded.water(tile, DAY_LENGTH_MINUTES / 3));
    EXPECT_TRUE(loaded.water(tile, 2 * DAY_LENGTH_MINUTES / 3));
    loaded.advance_day();
    ASSERT_TRUE(loaded.soil().at(tile).get_crop().has_value());
    EXPECT_EQ(loaded.soil().at(tile).get_crop()->get_days_growing(), 1u);
}

TEST(FarmTest, SnapshotIncludesAnimals) {
    Farm farm;
    ASSERT_TRUE(farm.add_animal(AnimalType::COW, TilePos(10, 20)));
    ASSERT_TRUE(farm.add_animal(AnimalType::HEN, TilePos(5, 15)));

    WorldSnapshot snapshot;
    farm.fill_snapshot(snapshot, 0);

    ASSERT_EQ(snapshot.animals.size(), 2u);
    EXPECT_EQ(snapshot.animals[0].animal_id, 1u);
    EXPECT_EQ(snapshot.animals[0].type, AnimalType::COW);
    EXPECT_EQ(snapshot.animals[0].pos_x, 10u);
    EXPECT_EQ(snapshot.animals[0].pos_y, 20u);
    EXPECT_FALSE(snapshot.animals[0].is_ready);

    EXPECT_EQ(snapshot.animals[1].animal_id, 2u);
    EXPECT_EQ(snapshot.animals[1].type, AnimalType::HEN);
    EXPECT_EQ(snapshot.animals[1].pos_x, 5u);
    EXPECT_EQ(snapshot.animals[1].pos_y, 15u);
}

TEST(FarmTest, CollectBodiesIncludesAllAnimals) {
    Farm farm;
    ASSERT_TRUE(farm.add_animal(AnimalType::COW, TilePos(10, 20)));
    ASSERT_TRUE(farm.add_animal(AnimalType::HEN, TilePos(5, 15)));

    std::vector<const Body*> bodies;
    farm.collect_bodies(bodies);

    ASSERT_EQ(bodies.size(), 2u);
    EXPECT_FLOAT_EQ(bodies[0]->pos.x, 10.5f);
    EXPECT_FLOAT_EQ(bodies[0]->pos.y, 21.0f);
    EXPECT_FLOAT_EQ(bodies[1]->pos.x, 5.5f);
    EXPECT_FLOAT_EQ(bodies[1]->pos.y, 16.0f);
}

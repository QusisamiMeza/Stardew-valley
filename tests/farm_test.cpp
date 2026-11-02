#include "game/farm/farm.h"

#include <vector>

#include <gtest/gtest.h>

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
    farm.water(TilePos{3, 5});
    farm.till(TilePos{3, 5});

    EXPECT_EQ(farm.soil().size(), 1u);
    EXPECT_TRUE(farm.is_watered(TilePos{3, 5}));
}

// Regar el pasto no existe: sobre tierra sin tratar no pasa nada, y sobre todo
// no se crea un surco.
TEST(FarmTest, WaterOnUntilledTileDoesNothing) {
    Farm farm;

    farm.water(TilePos{3, 5});

    EXPECT_FALSE(farm.is_watered(TilePos{3, 5}));
    EXPECT_FALSE(farm.is_tilled(TilePos{3, 5}));
    EXPECT_TRUE(farm.soil().empty());
}

TEST(FarmTest, WaterOnTilledTileWetsIt) {
    Farm farm;

    farm.till(TilePos{3, 5});
    EXPECT_FALSE(farm.is_watered(TilePos{3, 5}));

    farm.water(TilePos{3, 5});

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

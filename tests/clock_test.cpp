#include <cmath>
#include <limits>

#include <gtest/gtest.h>

#include "game/game_clock.h"

// El tick del game loop. Con los tiempos del enunciado un paso de 15 minutos
// dura 10.5 s reales, o sea 169.35 ticks: a proposito no es una cantidad
// entera de ticks.
constexpr float TICK_SECONDS = 0.062f;

// Los tests sacan la duracion del paso del propio reloj (seconds_per_step) en
// vez de recalcularla, asi no se rompen si cambia el TIME_SCALE.

TEST(GameClockTest, StartsAtDayOneAtSixAm) {
    GameClock clock;

    EXPECT_EQ(clock.day(), 1u);
    EXPECT_EQ(clock.hour(), 6u);
    EXPECT_EQ(clock.minute(), 0u);
    EXPECT_EQ(clock.elapsed(), 0u);
    EXPECT_EQ(clock.minute_of_day(), 6u * 60u);
    EXPECT_FALSE(clock.is_day_over());
}

// Un tick solo no mueve la aguja: el reloj salta de a MINUTES_PER_STEP.
TEST(GameClockTest, OneTickDoesNotMoveTheClock) {
    GameClock clock;

    EXPECT_FALSE(clock.advance(TICK_SECONDS));

    EXPECT_EQ(clock.minute(), 0u);
    EXPECT_EQ(clock.elapsed(), 0u);
}

// Acumula ticks hasta completar un paso y recien ahi salta.
TEST(GameClockTest, AdvancesOneStepAfterEnoughTicks) {
    GameClock clock;

    // Un tick menos de lo necesario: todavia no salta.
    const int ticks_per_step = static_cast<int>(clock.seconds_per_step() / TICK_SECONDS);
    for (int i = 0; i < ticks_per_step; ++i) {
        clock.advance(TICK_SECONDS);
    }
    ASSERT_EQ(clock.elapsed(), 0u);

    clock.advance(TICK_SECONDS);

    EXPECT_EQ(clock.elapsed(), MINUTES_PER_STEP);
    EXPECT_EQ(clock.hour(), 6u);
    EXPECT_EQ(clock.minute(), MINUTES_PER_STEP);
}

// El resto del acumulador no se pierde: cuatro pasos siguen cayendo donde
// corresponde aunque cada paso no sea un numero entero de ticks.
TEST(GameClockTest, DoesNotDriftAcrossSeveralSteps) {
    GameClock clock;

    const int ticks = static_cast<int>(4.0f * clock.seconds_per_step() / TICK_SECONDS) + 1;
    for (int i = 0; i < ticks; ++i) {
        clock.advance(TICK_SECONDS);
    }

    EXPECT_EQ(clock.elapsed(), 4u * MINUTES_PER_STEP);
    EXPECT_EQ(clock.hour(), 7u);
    EXPECT_EQ(clock.minute(), 0u);
}

// Un tick demorado vale varios pasos de una.
TEST(GameClockTest, ALongDeltaAppliesSeveralSteps) {
    GameClock clock;

    clock.advance(clock.seconds_per_step() * 3.0f);

    EXPECT_EQ(clock.elapsed(), 3u * MINUTES_PER_STEP);
}

// Delta no positivo o NaN no mueven el reloj ni ensucian el acumulador.
TEST(GameClockTest, NonPositiveOrNaNDeltaIsIgnored) {
    GameClock clock;

    EXPECT_FALSE(clock.advance(0.0f));
    EXPECT_FALSE(clock.advance(-5.0f));
    EXPECT_FALSE(clock.advance(std::nanf("")));
    ASSERT_EQ(clock.elapsed(), 0u);

    // Despues de la basura sigue contando bien.
    clock.advance(clock.seconds_per_step());
    EXPECT_EQ(clock.elapsed(), MINUTES_PER_STEP);
}

// A las 2:00 se detiene, lo reporta una sola vez y no sigue avanzando.
TEST(GameClockTest, StopsAtTwoAmAndReportsItOnce) {
    GameClock clock;

    const int steps_per_day = DAY_LENGTH_MINUTES / MINUTES_PER_STEP;
    bool ended = false;
    for (int i = 0; i < steps_per_day; ++i) {
        ended = clock.advance(clock.seconds_per_step());
    }

    EXPECT_TRUE(ended);
    EXPECT_TRUE(clock.is_day_over());
    EXPECT_EQ(clock.elapsed(), DAY_LENGTH_MINUTES);
    EXPECT_EQ(clock.hour(), 2u);
    EXPECT_EQ(clock.minute(), 0u);
    EXPECT_EQ(clock.minute_of_day(), 2u * 60u);

    // Ya termino: no vuelve a avisar ni se pasa de las 2:00.
    EXPECT_FALSE(clock.advance(clock.seconds_per_step() * 10.0f));
    EXPECT_EQ(clock.elapsed(), DAY_LENGTH_MINUTES);
    EXPECT_EQ(clock.day(), 1u);
}

// El dia no avanza solo: lo arranca start_new_day.
TEST(GameClockTest, StartNewDayResetsToSixAmAndBumpsTheDay) {
    GameClock clock;
    clock.advance(DAY_LENGTH_MINUTES * 60.0f);
    ASSERT_TRUE(clock.is_day_over());

    clock.start_new_day();

    EXPECT_EQ(clock.day(), 2u);
    EXPECT_EQ(clock.hour(), 6u);
    EXPECT_EQ(clock.minute(), 0u);
    EXPECT_EQ(clock.elapsed(), 0u);
    EXPECT_FALSE(clock.is_day_over());
}

// Las horas pasadas la medianoche vuelven a 0..2, no siguen en 24..26.
TEST(GameClockTest, WrapsPastMidnight) {
    GameClock clock;

    // 18 horas de juego desde las 6:00 son las 0:00.
    const int steps = 18 * 60 / MINUTES_PER_STEP;
    for (int i = 0; i < steps; ++i) {
        clock.advance(clock.seconds_per_step());
    }

    EXPECT_EQ(clock.hour(), 0u);
    EXPECT_EQ(clock.minute(), 0u);
    EXPECT_EQ(clock.minute_of_day(), 0u);
    EXPECT_FALSE(clock.is_day_over());
}

// La velocidad del dia cambia cuanto tarda un paso, no cuantos pasos tiene el dia.
TEST(GameClockTest, DaySpeedChangesThePace) {
    GameClock medium(DaySpeed::MEDIUM);
    GameClock fast(DaySpeed::FAST);
    GameClock slow(DaySpeed::SLOW);

    EXPECT_LT(fast.seconds_per_step(), medium.seconds_per_step());
    EXPECT_GT(slow.seconds_per_step(), medium.seconds_per_step());

    // Lo que a MEDIUM le alcanza para un paso justo.
    fast.advance(medium.seconds_per_step());
    slow.advance(medium.seconds_per_step());

    EXPECT_GT(fast.elapsed(), slow.elapsed());

    // La velocidad cambia la duracion del paso, no la cantidad de pasos del dia.
    GameClock fast_day(DaySpeed::FAST);
    const int steps_per_day = DAY_LENGTH_MINUTES / MINUTES_PER_STEP;
    bool ended = false;
    for (int i = 0; i < steps_per_day; ++i) {
        ended = fast_day.advance(fast_day.seconds_per_step());
    }
    EXPECT_TRUE(ended);
}


// El dia tiene que caer justo en las 2:00: si MINUTES_PER_STEP deja de dividir
// a DAY_LENGTH_MINUTES el ultimo paso se recorta y el dia dura menos.
TEST(GameClockTest, TheStepDividesTheDay) {
    EXPECT_EQ(DAY_LENGTH_MINUTES % MINUTES_PER_STEP, 0u);
    EXPECT_EQ(DAY_START_MINUTE + DAY_LENGTH_MINUTES, 26u * 60u);

    GameClock clock;
    const int steps_per_day = DAY_LENGTH_MINUTES / MINUTES_PER_STEP;
    for (int i = 0; i < steps_per_day - 1; ++i) {
        ASSERT_FALSE(clock.advance(clock.seconds_per_step()));
    }
    // Recien el ultimo paso termina el dia, ni antes ni despues.
    EXPECT_FALSE(clock.is_day_over());
    EXPECT_TRUE(clock.advance(clock.seconds_per_step()));
}

// hour() y minute() son minute_of_day() partido en dos: tiene que valer en
// todo el dia, incluida la vuelta de la medianoche.
TEST(GameClockTest, HourAndMinuteAgreeWithMinuteOfDay) {
    GameClock clock;

    const int steps_per_day = DAY_LENGTH_MINUTES / MINUTES_PER_STEP;
    for (int i = 0; i <= steps_per_day; ++i) {
        const uint16_t expected = (DAY_START_MINUTE + clock.elapsed()) % MINUTES_PER_DAY;
        ASSERT_EQ(clock.minute_of_day(), expected) << "paso " << i;
        ASSERT_EQ(clock.hour(), expected / 60u) << "paso " << i;
        ASSERT_EQ(clock.minute(), expected % 60u) << "paso " << i;
        ASSERT_LT(clock.hour(), 24u) << "paso " << i;
        clock.advance(clock.seconds_per_step());
    }
}

// El sobrante de un delta que no completa un paso no se tira: dos deltas de
// paso y medio son tres pasos, no dos.
TEST(GameClockTest, CarriesTheRemainderBetweenCalls) {
    GameClock clock;

    EXPECT_FALSE(clock.advance(clock.seconds_per_step() * 1.5f));
    ASSERT_EQ(clock.elapsed(), MINUTES_PER_STEP);

    EXPECT_FALSE(clock.advance(clock.seconds_per_step() * 1.5f));
    EXPECT_EQ(clock.elapsed(), 3u * MINUTES_PER_STEP);
}

// Un delta enorme (o infinito) frena en las 2:00 y avisa una sola vez, en vez
// de pasarse de largo o dar la vuelta al reloj.
TEST(GameClockTest, AHugeDeltaStopsAtTwoAm) {
    GameClock clock;

    EXPECT_TRUE(clock.advance(1e9f));
    EXPECT_EQ(clock.elapsed(), DAY_LENGTH_MINUTES);
    EXPECT_EQ(clock.hour(), 2u);
    EXPECT_EQ(clock.minute(), 0u);
    EXPECT_EQ(clock.day(), 1u);

    GameClock infinite;
    EXPECT_TRUE(infinite.advance(std::numeric_limits<float>::infinity()));
    EXPECT_EQ(infinite.elapsed(), DAY_LENGTH_MINUTES);
    EXPECT_TRUE(infinite.is_day_over());
}

// Tambien sirve para cortar el dia antes de las 2:00 (el enunciado lo pide
// cuando todos los jugadores quedan inconscientes).
TEST(GameClockTest, StartNewDayAlsoWorksMidDay) {
    GameClock clock;
    clock.advance(clock.seconds_per_step() * 5.0f);
    ASSERT_EQ(clock.elapsed(), 5u * MINUTES_PER_STEP);
    ASSERT_FALSE(clock.is_day_over());

    clock.start_new_day();

    EXPECT_EQ(clock.day(), 2u);
    EXPECT_EQ(clock.elapsed(), 0u);
    EXPECT_EQ(clock.hour(), 6u);
    EXPECT_FALSE(clock.is_day_over());

    // El acumulador tambien arranca limpio: un paso completo sigue siendo un paso.
    clock.advance(clock.seconds_per_step());
    EXPECT_EQ(clock.elapsed(), MINUTES_PER_STEP);
}

// El dia viaja como uint8 en el snapshot: al llegar a 255 se queda ahi en vez
// de volver a 0 (una partida de 255 dias no existe, pero el wrap si seria un bug).
TEST(GameClockTest, TheDayCounterSaturatesInsteadOfWrapping) {
    GameClock clock;

    for (int i = 0; i < 300; ++i) {
        clock.start_new_day();
    }

    EXPECT_EQ(clock.day(), 255u);
}

// La tabla de velocidades: lento 20 min reales, medio 14, rapido 8. Se chequea
// la proporcion y no los segundos, asi el test no depende del TIME_SCALE.
TEST(GameClockTest, TheSpeedRatiosFollowTheSpeedTable) {
    const float medium = GameClock(DaySpeed::MEDIUM).seconds_per_step();
    ASSERT_GT(medium, 0.0f);

    EXPECT_NEAR(GameClock(DaySpeed::SLOW).seconds_per_step() / medium, 20.0f / 14.0f, 0.001f);
    EXPECT_NEAR(GameClock(DaySpeed::FAST).seconds_per_step() / medium, 8.0f / 14.0f, 0.001f);
}

// El dia del enunciado dura 14 minutos reales. Hoy game_clock.cpp divide esa
// duracion por TIME_SCALE para poder probar, asi que lo que se puede exigir es
// que el dia sea esos 840 s divididos por un factor entero: si alguien cambia
// la duracion del dia el test se cae, y si devuelve TIME_SCALE a 1 no.
TEST(GameClockTest, TheMediumDayIsTheEnunciadoDayDividedByAnIntegerScale) {
    GameClock clock(DaySpeed::MEDIUM);

    const int steps_per_day = DAY_LENGTH_MINUTES / MINUTES_PER_STEP;
    const float day_seconds = clock.seconds_per_step() * static_cast<float>(steps_per_day);
    ASSERT_GT(day_seconds, 0.0f);

    const float scale = 14.0f * 60.0f / day_seconds;
    EXPECT_GE(scale, 1.0f);
    EXPECT_NEAR(scale, std::round(scale), 0.001f);
}

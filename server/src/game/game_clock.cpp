#include "game_clock.h"

namespace {

// TEMPORAL: para testear que el dia pase más rápido en lugar de 14 minutos, modificar.
constexpr float TIME_SCALE = 1.0f;

// Cuanto dura en tiempo real un dia completo. El del enunciado es el de MEDIUM.
float real_seconds_per_day(DaySpeed speed) {
    switch (speed) {
        case DaySpeed::SLOW:
            return 20.0f * 60.0f / TIME_SCALE;
        case DaySpeed::FAST:
            return 8.0f * 60.0f / TIME_SCALE;
        case DaySpeed::MEDIUM:
        default:
            return 14.0f * 60.0f / TIME_SCALE;
    }
}

}  // namespace

GameClock::GameClock(DaySpeed speed):
        current_day(1),
        elapsed_minutes(0),
        accumulator(0.0f),
        seconds_per_step_value(real_seconds_per_day(speed) * MINUTES_PER_STEP /
                               DAY_LENGTH_MINUTES) {}

bool GameClock::advance(float delta_seconds) {
    if (!(delta_seconds > 0.0f) || is_day_over()) {
        return false;
    }

    accumulator += delta_seconds;

    // un tick demorado puede valer mas de un paso.
    while (accumulator >= seconds_per_step_value) {
        accumulator -= seconds_per_step_value;
        elapsed_minutes += MINUTES_PER_STEP;

        if (elapsed_minutes >= DAY_LENGTH_MINUTES) {
            elapsed_minutes = DAY_LENGTH_MINUTES;
            accumulator = 0.0f;
            return true;
        }
    }

    return false;
}

void GameClock::start_new_day() {
    elapsed_minutes = 0;
    accumulator = 0.0f;
    // current_day viaja como uint8 en el snapshot.
    if (current_day < UINT8_MAX) {
        ++current_day;
    }
}

void GameClock::set_day(uint8_t day) { current_day = day == 0 ? 1 : day; }

uint8_t GameClock::day() const { return current_day; }

uint16_t GameClock::minute_of_day() const {
    return static_cast<uint16_t>((DAY_START_MINUTE + elapsed_minutes) % MINUTES_PER_DAY);
}

uint8_t GameClock::hour() const { return static_cast<uint8_t>(minute_of_day() / 60); }

uint8_t GameClock::minute() const { return static_cast<uint8_t>(minute_of_day() % 60); }

bool GameClock::is_day_over() const { return elapsed_minutes >= DAY_LENGTH_MINUTES; }

uint16_t GameClock::elapsed() const { return elapsed_minutes; }

float GameClock::seconds_per_step() const { return seconds_per_step_value; }

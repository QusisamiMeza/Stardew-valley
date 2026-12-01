#ifndef GAME_CLOCK_H
#define GAME_CLOCK_H

#include <cstdint>

#include "../config/time_config.h"

// El dia de juego va de las 6:00 a las 2:00 del dia siguiente: 20 horas, o
// 1200 minutos de juego, que segun el enunciado duran 14 minutos reales
constexpr uint16_t DAY_START_MINUTE = 6 * 60;
constexpr uint16_t DAY_LENGTH_MINUTES = 20 * 60;
constexpr uint16_t MINUTES_PER_DAY = 24 * 60;

// El reloj no avanza de a un minuto: salta en bloques. Tiene que dividir a
// DAY_LENGTH_MINUTES (con 15 son 80 pasos por dia; con 30, 40).
constexpr uint16_t MINUTES_PER_STEP = 15;

// Reloj de una partida. Lleva el dia y la hora, y avanza acumulando el delta
// fijo del tick.
// Al llegar a las 2:00 el reloj se detiene y avisa: quien termina el dia es
// start_new_day(), porque el enunciado pide el Ok de todos los jugadores.
class GameClock {
public:
    explicit GameClock(DaySpeed speed = DaySpeed::MEDIUM);

    // Avanza el reloj. Devuelve true solo en la llamada que llega a las 2:00.
    bool advance(float delta_seconds);

    // Vuelve a las 6:00 y suma un dia.
    void start_new_day();

    // Restaura el dia desde un save. El dia nunca puede ser 0.
    void set_day(uint8_t day);

    uint8_t day() const;
    uint8_t hour() const;
    uint8_t minute() const;

    // Minuto del dia ya envuelto (0 a 1439), que es lo que va al snapshot: el
    // cliente saca la hora con /60 y %60 sin saber a que hora arranca el dia.
    uint16_t minute_of_day() const;

    bool is_day_over() const;

    // Minutos de juego transcurridos desde las 6:00 (0 a 1200).
    uint16_t elapsed() const;

    // Segundos reales que tarda un paso de MINUTES_PER_STEP.
    float seconds_per_step() const;

private:
    uint8_t current_day;
    uint16_t elapsed_minutes;
    float accumulator;
    float seconds_per_step_value;
};

#endif  // GAME_CLOCK_H

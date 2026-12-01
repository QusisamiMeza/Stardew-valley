#ifndef VITALITY_H
#define VITALITY_H

#include <cstdint>

class Vitality {
public:
    explicit Vitality(uint16_t ch = 10, uint16_t mh = 10, uint16_t ce = 10, uint16_t me = 10):
            current_health(ch), max_health(mh), current_energy(ce), max_energy(me) {}

    uint16_t get_health() const;
    uint16_t get_max_health() const;
    uint16_t get_energy() const;
    uint16_t get_max_energy() const;

    void restore_state(uint16_t cur_hp, uint16_t max_hp, uint16_t cur_nrg, uint16_t max_nrg);

    uint8_t health_percent() const;
    uint8_t energy_percent() const;
    bool is_exhausted() const;
    bool is_badly_hurt() const;
    bool is_unconscious() const;
    void take_damage(uint16_t amount);
    // Si no recuerdo mal es constante según enunciado.
    void spend_energy(uint16_t amount);
    // Jugador descansó
    void restore_full();
    // No descansó o se desmayó
    void restore_half();

    void set_health(uint16_t amount);

    void set_energy(uint16_t amount);

    void boost_max_stats(uint16_t percentage);

private:
    // Suma sin dar la vuelta: si se pasa del maximo de uint16_t, queda en el maximo.
    uint16_t add_saturating(uint16_t current, uint32_t amount) const;

    uint16_t current_health;
    uint16_t max_health;
    uint16_t current_energy;
    uint16_t max_energy;
};

#endif

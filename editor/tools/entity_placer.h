#ifndef ENTITY_PLACER_H
#define ENTITY_PLACER_H

// Operaciones que EntityTool necesita del editor
class EntityPlacer {
public:
    // Coloca en la celda la entidad del asset seleccionado (NPC, cama)
    virtual void place_entity(int row, int col) = 0;
    // Borra la entidad de la celda, si hay una (los portales no cuentan)
    virtual void remove_entity(int row, int col) = 0;

    virtual ~EntityPlacer() = default;
};

#endif  // ENTITY_PLACER_H

# Plan de refactor de `Room`

## Objetivo

Dividir `server/src/game/dungeon/room.cpp` en componentes con una sola responsabilidad, dejando `Room` como fachada que delega. La lógica observable no cambia: mismos spawn, mismos IDs, mismo RNG, mismos eventos, mismos snapshots y mismos efectos de colisión/daño.

## Reglas del refactor

- Firmas en `.h`, implementaciones en `.cpp`, incluso getters.
- Sin `static`, sin `constexpr`, sin namespaces anónimos. Los helpers pasan a ser métodos privados de la clase que corresponda.
- `const` para valores fijos locales, por ejemplo `const uint16_t default_chest_gold = 100;`.
- Componentes por valor dentro de `Room`, creados en el stack. Solo heap para `std::unique_ptr<Enemy>` y para el mapa de creación de enemigos.
- Clases con estado: copia y asignación borradas; move por defecto cuando sea seguro.
- Raw pointers solo como vistas no dueñas: `Enemy* place_enemy(...)` y `find_alive_enemy_at(...)` se mantienen igual.
- Sin referencias guardadas como miembros hacia `Room` u otros componentes: eso rompería el `Room(Room&&)` actual. Las dependencias se pasan por parámetro.
- Reemplazar el `switch` de `make_enemy` por un mapa de opciones.
- Reemplazar `std::erase`/`std::erase_if` y loops con iteradores por loops `for` tradicionales que reconstruyan el contenedor.
- No agregar funcionalidad nueva: no tocar chat, anti-spam, persistencia, config injection, `World::set_map`, ni recarga de cofres en `reset`.

## Responsabilidades detectadas en `room.cpp`

| Responsabilidad actual | Código actual |
|---|---|
| Leer hints del editor y cofres | `load_editor_hints` |
| Consultar celdas libres/ocupadas | `is_tile_occupied`, `collect_walkable_tiles`, `collect_spawnable_tiles`, `find_free_cluster`, `is_near_portal`, `has_trap_at` |
| Rocas minerales | `spawn_minerals`, `clear_minerals`, `find_rock_at`, `hit_rock` |
| Creación y ciclo de vida de enemigos | `make_enemy`, `is_vampire`, `spawn_group`, `spawn_vampire_pair`, `add_enemy`, `place_enemy`, `has_skull`, IDs |
| Combate cuerpo a cuerpo | `hit_enemy`, drops, `find_alive_enemy_at` |
| Simulación por tick de enemigos | `update`, `find_closest_prey`, `check_blood_spilled` |
| Proyectiles | `update_projectiles`, vector e ID |
| Trampas | `spawn_traps`, `spawn_spikes`, `spawn_flamethrowers`, `collect_flamethrower_walls`, `random_initial_delay`, `update_traps` |
| Registro de daño a jugadores | `damaged_players`, `damage_player`, `player_took_damage`, `clear_player_damage_status` |
| Snapshot | `fill_snapshot` |
| Orquestación | `reset`, `update` |

## Estructura propuesta

Nuevos archivos en `server/src/game/dungeon/`:

| Archivo | Clase / tipo | Estado propio | Responsabilidad |
|---|---|---|---|
| `dungeon_chest.h` | `DungeonChest` | Datos | Sacar el struct de `room.h`. Sin lógica. |
| `hit_enemy_result.h` | `HitEnemyResult` | Datos | Sacar el struct de `room.h`. Sin lógica. |
| `mineral_manager.h/.cpp` | `MineralManager`, `RockHitResult` | `rocks`, `next_rock_id` | Spawnear, limpiar y golpear rocas. |
| `enemy_manager.h/.cpp` | `EnemyManager` | `enemies`, `next_enemy_id`, `next_group_id`, `enemy_creators` | Spawn de grupos/parejas, búsquedas, bodies, skull, melee, avance de IA por tick, creación de enemigos e IDs. |
| `projectile_manager.h/.cpp` | `ProjectileManager` | `projectiles`, `next_projectile_id` | Guardar, mover y descartar proyectiles. |
| `trap_manager.h/.cpp` | `TrapManager` | `traps`, `next_trap_id` | Spawnear pinches/lanzallamas y avanzar sus timers. |
| `player_damage_manager.h/.cpp` | `PlayerDamageManager` | `damaged_players` | Aplicar daño y registrar que el jugador fue dañado. |

> **Nota:** No se crean clases sin estado propio (`RoomTileQuery`, `EnemySimulation`, `RoomSnapshotAppender`): una clase sin estado es un namespace disfrazado.
> Las consultas de tile (`is_tile_occupied`, `collect_walkable_tiles`, etc.) necesitan ver `rocks`, `enemies` y `traps` a la vez; quedan como métodos privados de `Room` para evitar firmas largas.
> `EnemyManager` absorbe la simulación por tick (`find_closest_prey`, `advance_enemies`) y la creación de enemigos mediante un mapa interno, eliminando el `switch` y la clase `EnemyFactory` separada.
> El snapshot se llena desde `Room::append_entities_to_snapshot` llamando directamente a los vectores de cada componente.
> `EnemySpawnHintRegistry` y `DungeonChestCollection` eran wrappers de un `std::vector`. Se mantienen como `std::vector<TilePos> enemy_spawn_hints` y `std::vector<DungeonChest> chests` en `Room`, con dos métodos privados: `load_spawn_hints_from_zone` y `load_chests_from_zone`.

`Room` conserva solamente:

```cpp
uint16_t zone_id;
uint8_t room_level;
CombatConfig config;
std::mt19937 random_engine;

std::vector<TilePos>      enemy_spawn_hints;
std::vector<DungeonChest> chests;
MineralManager              minerals;
EnemyManager               enemies;
ProjectileManager           projectiles;
TrapManager                 traps;
PlayerDamageManager       damage_manager;
```

`random_engine` se pasa por referencia a los componentes que sortean. No se centraliza en `World` ni se cambia la semilla: eso alteraría los resultados.

## Renombres públicos

Se actualizan `Dungeon` y tests, sin cambiar lógica.

| Nombre actual | Nombre propuesto |
|---|---|
| `Room::update` | `Room::advance_simulation` |
| `Room::reset` | `Room::reset_room_contents` |
| `Room::fill_snapshot` | `Room::append_entities_to_snapshot` |
| `Room::has_skull` | `Room::contains_skull_enemy` |
| `Room::player_took_damage` | `Room::player_received_damage` |
| `Room::clear_player_damage_status` | `Room::clear_player_damage_record` |
| `Room::collect_bodies` | `Room::collect_enemy_bodies` |
| `Room::find_free_cluster` | `Room::collect_free_tiles_around` (privado) |
| `Room::collect_walkable_tiles` | `Room::collect_unoccupied_walkable_tiles` (privado) |
| `Room::collect_spawnable_tiles` | `Room::collect_enemy_spawn_tiles` (privado) |
| `Room::collect_flamethrower_walls` | `TrapManager::collect_flamethrower_damage_tiles` (privado) |
| `Room::is_near_portal` | `TrapManager::is_adjacent_to_portal` (privado) |
| `Room::has_trap_at` | `Room::has_trap_at` (sin cambio, ya es claro) |
| `Room::check_blood_spilled` | `PlayerDamageManager::notify_vampires_about_blood` |
| `Room::random_initial_delay` | `TrapManager::generate_initial_delay` (privado) |
| `Room::take_enemy_id` / `take_group_id` | `EnemyManager::allocate_enemy_id` / `allocate_group_id` |

## Helpers del namespace anónimo actual

Los cuatro helpers del `namespace {}` de `room.cpp` tienen nuevo hogar:

| Helper actual | Nuevo hogar |
|---|---|
| `make_enemy(type, ...)` | `EnemyManager::create_enemy(type, ...)` (privado, usa el mapa interno) |
| `is_vampire(type)` | `EnemyManager::is_vampire_type(type)` (privado) |
| `tile_center(tile)` | `EnemyManager::tile_center(tile)` (privado) |
| `tile_of(enemy)` | `EnemyManager::tile_position_of(enemy)` (privado) |

## Delegación de `Room`

- `load_editor_hints(zone)`: llama a los privados `load_spawn_hints_from_zone(zone)` y `load_chests_from_zone(zone)`, que iteran `zone.entities()` cada uno.
- `spawn_minerals(...)`: delega en `minerals.spawn(...)` pasando `config`, `random_engine` y los resultados de las consultas de tile como parámetros.
- `hit_rock(...)`: llama a `minerals.hit(...)`. Ese método devuelve `RockHitResult { hit_occurred, orc_ambush_tile }`. Si hay `orc_ambush_tile`, `Room` llama a `enemies.spawn_group(..., EnemyType::ORC, tile, ...)`. El evento se graba dentro de `MineralManager`, igual que hoy.
- `hit_enemy(...)`: delega en `enemies.hit_enemy(...)`. Se conserva `HitEnemyResult` con `death_event` y el otorgamiento de oro/items.
- `open_chest(...)`: busca en `chests` y aplica la recompensa directamente en `Room` (es un `for` de dos líneas).
- `spawn_traps(...)`: delega en `traps.spawn(...)`.
- `spawn_enemies(...)`:
  1. `enemies.clear_enemies_and_reset_ids()`.
  2. `projectiles.clear_projectiles_and_reset_ids()`.
  3. Early return si `room_level == DUNGEON_ENTRANCE_LEVEL`.
  4. Obtener tipos disponibles, quitar `FEMALE_VAMPIRE`, shufflear candidatos y spawn de grupos.
- `advance_simulation(...)`: en este orden exacto:
  1. `enemies.advance_enemies(...)` — incluye IA, movimiento, proyectiles propios y melee.
  2. `projectiles.advance(...)`.
  3. `traps.advance(...)`.
- `reset_room_contents(...)`: en este orden exacto:
  1. `enemies.clear()`.
  2. `damage_manager.clear()`.
  3. `minerals.clear_from_zone(zone)`.
  4. `traps.spawn(...)`.
  5. `minerals.spawn(...)`.
  6. `spawn_enemies(zone)`.- `append_entities_to_snapshot(...)`: método privado en `Room` que llena el snapshot en orden enemies → projectiles → minerals, excluyendo rocas destruidas.

## Mapa de creación de enemigos en `EnemyManager`

El `switch` de `make_enemy` se reemplaza por un mapa dentro de `EnemyManager`:

```cpp
// enemy_manager.h (privado)
using EnemyCreator = std::function<std::unique_ptr<Enemy>(uint32_t, uint32_t, uint16_t, Position, const EnemyConfig&)>;
std::unordered_map<EnemyType, EnemyCreator> enemy_creators;

std::unique_ptr<Enemy> create_enemy(EnemyType type, uint32_t enemy_id, uint32_t group_id,
                                    uint16_t room_level, Position start, const EnemyConfig& stats);
```

El mapa se rellena en el constructor de `EnemyManager`, una sola vez:

```cpp
// enemy_manager.cpp
EnemyManager::EnemyManager() {
    enemy_creators[EnemyType::SKELETON] = [](uint32_t enemy_id, uint32_t group_id,
                                              uint16_t room_level, Position start,
                                              const EnemyConfig& stats) {
        return std::make_unique<Skeleton>(enemy_id, group_id, room_level, start, stats);
    };
    // ... un bloque por tipo ...
}
```

El método `create_enemy` hace la búsqueda con un find simple:

```cpp
std::unique_ptr<Enemy> EnemyManager::create_enemy(EnemyType type, uint32_t enemy_id,
                                                   uint32_t group_id, uint16_t room_level,
                                                   Position start, const EnemyConfig& stats) {
    auto creator = enemy_creators.find(type);
    if (creator == enemy_creators.end()) {
        return nullptr;
    }
    return creator->second(enemy_id, group_id, room_level, start, stats);
}
```

`creator->second(...)` es el valor del par del mapa (la función), y se llama directamente. No hay aritmética de iteradores ni desreferencias raras.

## Limpieza de iteradores y algoritmos

- `ProjectileManager::advance`: reconstruir `surviving_projectiles` con un `for` sobre el vector actual; luego `projectiles = std::move(surviving_projectiles)`.
- `TrapManager::advance`: el loop de `player_cooldowns` con iterador (`it->second -= delta_time; it = erase(it)`) se reemplaza por un `for` que reconstruye el mapa en uno nuevo y luego lo mueve.
- `EnemyManager::spawn_for_level`: reemplazar `std::erase(available, FEMALE_VAMPIRE)` y `std::erase(available, SKULL)` por vectores filtrados con un `for`.
- `TrapManager::collect_flamethrower_damage_tiles` y `TrapManager::spawn_spikes`: reemplazar los dos `std::erase_if` por vectores filtrados.
- Mantener `std::shuffle`, `std::min` y `std::abs`: son legibles y `shuffle` consume el RNG exacto actual.
- No usar `any_of`, `find_if`, `transform` ni `*(it)`.

## Limpieza puntual

- Eliminar los dos `std::cout` de debug en `spawn_spikes` y `spawn_flamethrowers` (imprimen coordenadas en consola).
- Eliminar los `TODO` de `load_editor_hints` y de `spawn_spikes`/`spawn_flamethrowers` sobre integración con hints: esa integración no está en el scope.

## Invariantes a preservar

- Orden de spawn: traps → minerales → enemigos; en inicialización, hints → traps → minerales → enemigos.
- `next_rock_id` nunca se reinicia; `next_trap_id` se reinicia en `spawn_traps`; los IDs de enemigo/proyectil/grupo se reinician en `spawn_enemies`.
- Nivel de entrada no spawnea minerales, trampas ni enemigos.
- Máximo un `SKULL` y no spawnear `FEMALE_VAMPIRE` desde `spawn_enemies`.
- Vampiros siguen enlazados con raw non-owning pointers y el despertar por sangre sigue notificando solo cadáveres.
- Enemigos muertos siguen incluidos en `collect_enemy_bodies`.
- `find_closest_prey` filtra por `body.player_zone_id`; `TrapManager` filtra por `player.zone_id()`. No unificar.
- El daño de trampas/proyectiles/melee sigue pasando por `PlayerDamageManager`, para que la sangre despierte vampiros igual que hoy.
- `place_enemy` sigue devolviendo un `Enemy*` válido hasta el siguiente clear/respawn.
- Los cofres no se recierran en `reset_room_contents`.
- `World::update`, `Dungeon::update` y snapshots siguen operando solo sobre zonas ocupadas; ese filtro queda fuera de `Room`.

## Orden de implementación

1. Sacar `DungeonChest` y `HitEnemyResult` a sus headers; registrar archivos en `server/CMakeLists.txt`.
2. Extraer `MineralManager` con `RockHitResult`; ajustar `hit_rock` para disparar la emboscada desde `Room`.
3. Extraer `EnemyManager` (incluye spawn, búsquedas, melee, avance de IA y mapa de creación); eliminar el `namespace {}` de `room.cpp`.
4. Extraer `ProjectileManager` y `PlayerDamageManager`.
5. Extraer `TrapManager`.
6. Convertir `Room` en fachada: aplicar renombres, eliminar `std::cout` y `TODO`, y actualizar `dungeon.cpp` y los tests.
7. Pasada de legibilidad: nombres de variables completos, loops de reconstrucción y comentarios mínimos.

No se crea un nuevo archivo de tests; se ajustan los existentes.

## Verificación

La siguiente verificacion la hace el usuario, no el agente de IA.
Evitar gastar tokens en compilar.

```bash
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build -j3
ctest --test-dir build --output-on-failure
```

NO CORRER PRE-COMMIT

No hay targets `lint` ni `typecheck`; la compilación cumple ese rol.

## Definition of done

- `room.cpp` queda como orquestador corto, sin vectores de entidades ni algoritmos de spawn.
- Cada responsabilidad listada vive en su propio `.h/.cpp`.
- Ningún nuevo `static`, `constexpr`, namespace anónimo, `*(it)` ni `it.increment`.
- Sin `std::cout` de debug ni `TODO` pendientes.
- Compila y pasan todos los tests existentes.
- El diff de comportamiento es cero: solo cambiaron nombres y ubicación del código.

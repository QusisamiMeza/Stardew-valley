# Spec: eventos de juego y efectos de sonido

2026-11-19

## Contexto y objetivo

El server va a mandar un mensaje `GAME_EVENTS` por tick con lo que efectivamente ocurrió en el mundo. El cliente lo usa para reproducir efectos de sonido solo cuando una acción tuvo efecto.

Hoy el cliente solo reproduce la música de cada zona y los pasos. Los sonidos de herramientas y de compra se sacaron porque el server marca `USE_TOOL` en cada intento, y el efecto se valida después en `World::apply_tool_use`. Resultado: el sonido salía aunque la acción fallara (arar dos veces, regar pasto, picar donde no hay roca).

Inferir acciones comparando snapshots (por ejemplo `modified_tiles`) es frágil y no cubre pico, espada ni cofres. Por eso el server tiene que avisar qué pasó, con eventos del juego y no del audio: el cliente decide qué hace con cada uno.

```
SERVER
  Sistemas            -->  GameEventLog         -->  WorldUpdateResult  -->  GameLoop y Match
  (FarmingSystem,          record() al confirmar      trae los events         broadcast_events
   Room, swing_sword)      take() en cada tick        del tick                opcode 0x0A
                                                                                    |
                                                                     mensaje GAME_EVENTS
                                                                                    v
CLIENTE
  AudioManager        <--  ClientApp            <--  Queue<GameEvents>  <--  ReceiverThread
  misma zona y             vacía toda la cola         un lote por tick        receive_game_events
  a 10 tiles o menos       y llama a play_events      sin descartar           push a la cola
```

El evento nace en el sistema que confirma la acción y llega al audio sin pasar por el snapshot. El filtro por zona y radio ocurre recién en `AudioManager`.

## Alcance

Esta versión cubre seis eventos: los tres que ya tienen sonido (arar, regar, picar) y los dos de espada, que salen gratis del `HitEnemyResult` existente.

| Evento | Origen en el server | Sonido |
| --- | --- | --- |
| `SOIL_TILLED` | `FarmingSystem::till` | `plow` |
| `SOIL_WATERED` | `FarmingSystem::water` | `water` |
| `ROCK_HIT` | `Room::hit_rock` | `mine` |
| `ROCK_BROKEN` | `Room::hit_rock` | `mine` |
| `ENEMY_HIT` | `World::swing_sword` | ninguno todavía |
| `ENEMY_KILLED` | `World::swing_sword` | ninguno todavía |

Queda afuera, para versiones siguientes:

- Plantar, cosechar y cofres (colocar, depositar, retirar): se suman cuando haya archivos de sonido.
- Compras: pasan por los comandos de chat de Pierre y Marnie (`handle_buy`), así que el log tiene que llegar a los mercaderes. El sonido `purchase` ya existe en `SoundCatalog`.
- Atenuación por distancia: se decidió un corte seco.
- Filtrar eventos por zona en el server: el snapshot ya se manda a todos, así que los eventos también.

## Modelo compartido (common)

Un evento dice qué pasó, quién lo causó y dónde. No sabe nada de audio ni de cómo se serializa.

`GameEventType` va en `common/protocol/protocol_enums.h`, junto a los demás enums del protocolo:

```cpp
enum class GameEventType : uint8_t {
    SOIL_TILLED  = 0x01,
    SOIL_WATERED = 0x02,
    ROCK_HIT     = 0x03,
    ROCK_BROKEN  = 0x04,
    ENEMY_HIT    = 0x05,
    ENEMY_KILLED = 0x06,
};
```

Los structs van en un archivo nuevo, `common/protocol/messages/game_events.h`:

```cpp
struct GameEvent {
    GameEventType type = GameEventType::SOIL_TILLED;
    uint16_t zone_id = 0;   // zona donde ocurrió
    uint16_t tile_x = 0;    // celda del efecto
    uint16_t tile_y = 0;
};

struct GameEvents {
    uint32_t tick = 0;              // mismo tick que el snapshot de ese ciclo
    std::vector<GameEvent> events;
};
```

- La celda es la del efecto (la tierra arada, la roca, el enemigo), no la del jugador.

## Protocolo

Se agrega el opcode `GAME_EVENTS = 0x0A` a `ServerEventType`. Viaja un mensaje por tick, solo si hubo eventos, en big-endian como el resto (`htonl`/`htons`).

| Campo | Tipo | Bytes |
| --- | --- | --- |
| opcode | `uint8` | 1 |
| tick | `uint32` | 4 |
| cantidad de eventos | `uint16` (`send_vector`) | 2 |
| por evento: type | `uint8` | 1 |
| por evento: actor_id | `uint32` | 4 |
| por evento: zone_id | `uint16` | 2 |
| por evento: tile_x | `uint16` | 2 |
| por evento: tile_y | `uint16` | 2 |

Cada evento ocupa 11 bytes, y el encabezado 7.

Métodos nuevos, con la misma forma que `send_inventory` y `receive_inventory`:

- `ServerProtocol::send_game_events(const GameEvents&)` y el auxiliar privado `send_game_event(const GameEvent&)`.
- `ClientProtocol::receive_game_events()` y `receive_game_event()`.
- `Sender::send_payload(const GameEvents&)` en `server/src/client_handler/sender.cpp`.

## Server

Cada sistema registra el evento en el mismo lugar donde la acción se confirma, así un intento fallido nunca genera uno. World junta lo del tick y el GameLoop lo envía.

### GameEventLog

Clase nueva en `server/src/game/game_event_log.h`. Es genérica: no conoce Farm, Dungeon ni Player.

```cpp
class GameEventLog {
public:
    void record(const GameEvent& event);
    // Devuelve lo acumulado y deja el log vacío.
    std::vector<GameEvent> take();

private:
    std::vector<GameEvent> events;
};
```

`World` tiene un `GameEventLog event_log` como miembro y lo pasa por parámetro, igual que hoy pasa `energy_cost`.

### Puntos de emisión

Cada golpe genera exactamente un evento, así el cliente reproduce un sonido por acción.

| Método | Firma nueva | Cuándo registra |
| --- | --- | --- |
| `FarmingSystem::till` | `+ GameEventLog& events` | `SOIL_TILLED` después de `farm.till(tile)` |
| `FarmingSystem::water` | `+ GameEventLog& events` | `SOIL_WATERED` después de un `farm.water(...)` exitoso |
| `Dungeon::handle_pickaxe` | `+ GameEventLog& events` | no registra: se lo pasa a `Room::hit_rock` |
| `Room::hit_rock` | `+ GameEventLog& events` | `ROCK_BROKEN` si `result.rock_destroyed`; si no, `ROCK_HIT` |
| `World::swing_sword` | sin cambios | `ENEMY_KILLED` si hay `death_event`; si no, `ENEMY_HIT` si `hit_occurred` |

- `actor_id` es el id del jugador que actúa, `zone_id` es `zone.id()` y la celda es `tile`.
- No cambia ningún valor de retorno y no se agrega ningún bool. `Room::hit_rock` y `Dungeon::handle_pickaxe` ya devuelven `bool`, y ese bool se deja como está.
- Los guards de `apply_tool_use` siguen igual. El evento sale a la mitad de la animación, así que el sonido coincide con el golpe.

### World

- `WorldUpdateResult` suma `std::vector<GameEvent> events`.
- Al final de `World::update`: `result.events = event_log.take();`.
- Los comandos se procesan antes de `update` en el mismo tick, así que esto también junta lo registrado durante el dispatch (para cuando se sumen cofres y cosecha).

### GameLoop, delegate y Match

En `GameLoop::run`, después de `delegate.broadcast(snapshot)`:

```cpp
if (!result.events.empty()) {
    delegate.broadcast_events(GameEvents{snapshot.current_tick, result.events});
}
```

- `GameLoopDelegate` suma `virtual void broadcast_events(const GameEvents& events) = 0;`.
- `Match::broadcast_events` llama a `clients.broadcast_to_playing(ServerMessage(events))`, igual que `Match::broadcast`.
- `ServerMessage` suma `GameEvents` como alternativa del variant.
- Hay que actualizar los delegates falsos de `tests/world_test.cpp` y `tests/gift_test.cpp`.

## Cliente

El cliente procesa todos los lotes de eventos que llegan, sin quedarse con el último, y reproduce los que ocurren en tu zona a 10 tiles o menos.

### Recepción

- `ReceiverThread` suma un handler para `ServerEventType::GAME_EVENTS` que hace `events_queue.push(protocol.receive_game_events())`.
- `ClientNetwork` suma `Queue<GameEvents> events_queue` y `bool try_pop_game_events(GameEvents& events)`, como las colas de chat e inventario.

### ClientApp

En el loop de `client_app.cpp`, después de `audio.update(last_snapshot)`, así la posición del oyente ya está actualizada:

```cpp
GameEvents events;
while (network.try_pop_game_events(events)) {
    audio.play_events(events);
}
```

El `while` vacía la cola entera, así que no se pierde ningún evento aunque el cliente saltee snapshots.

### AudioManager

```cpp
const float EVENT_HEARING_RADIUS_TILES = 10.0f;

void AudioManager::play_events(const GameEvents& batch) {
    if (!last_snapshot) {
        return;  // todavía no hay oyente
    }
    for (const GameEvent& event: batch.events) {
        if (!is_audible(event, *last_snapshot)) {
            continue;
        }
        if (const auto id = catalog.effect_for(event.type)) {
            play_effect(*id);
        }
    }
}

bool AudioManager::is_audible(const GameEvent& event, const PlayerSnapshot& listener) const {
    if (event.zone_id != listener.zone_id) {
        return false;
    }
    const float dx = (event.tile_x + 0.5f) - listener.pos_x;
    const float dy = (event.tile_y + 0.5f) - listener.pos_y;
    return dx * dx + dy * dy <= EVENT_HEARING_RADIUS_TILES * EVENT_HEARING_RADIUS_TILES;
}
```

- Las posiciones de `PlayerSnapshot` ya están en tiles, así que el radio va en tiles. Se mide hasta el centro de la celda del evento.
- Corte seco: dentro del radio suena con el volumen de efectos normal (`DEFAULT_EFFECTS_VOLUME`); fuera, no suena.
- `play_effect` usa cualquier canal libre (`-1`). El canal 0 sigue reservado para los pasos. Si no hay canal libre, el error ya se captura y se loguea.
- El trabajo ocurre solo cuando llegan eventos, no en cada frame (límite de CPU del cliente).

### SoundCatalog

- `tool_effects` (mapa `ItemType` → id) pasa a ser `event_effects` (mapa `GameEventType` → id).
- `effect_for(ItemType)` pasa a ser `std::optional<std::string> effect_for(GameEventType) const`.
- Mapeo: `SOIL_TILLED` → `plow`, `SOIL_WATERED` → `water`, `ROCK_HIT` y `ROCK_BROKEN` → `mine`. Los eventos `ENEMY_*` no están en el mapa y devuelven `nullopt`.

### Precarga de efectos

Hoy `SoundManager::load` lee y decodifica cada archivo la primera vez que suena. Con `mine.ogg` eso puede causar un tirón en el primer golpe de pico. Para evitarlo, los efectos se cargan al arrancar:

```cpp
// sound_catalog.h
void preload_effects() const;

// sound_catalog.cpp
void SoundCatalog::preload_effects() const {
    for (const auto& [id, path]: effects) {
        try {
            sounds.load(path);
        } catch (const SDL2pp::Exception& e) {
            // Un efecto faltante no impide jugar: se loguea y se sigue con el resto.
            std::cerr << "No se pudo precargar el sonido '" << id << "': " << e.what() << '\n';
        }
    }
}
```

- `AudioManager` llama a `catalog.preload_effects()` en su constructor.
- Se cargan todos los efectos del catálogo (`water`, `plow`, `mine`, `purchase`, `steps`), no solo los que usan los eventos.
- La música no se precarga: `MusicPlayer` la maneja aparte.
- Si falta un archivo, se loguea al arrancar y el cliente sigue: la partida corre sin ese sonido, igual que hoy con `play_effect`.

## Tests

Cada evento se prueba en los dos casos: la acción válida registra exactamente un evento y la inválida no registra ninguno.

| Archivo | Casos |
| --- | --- |
| `tests/protocol_test.cpp` | ida y vuelta de `GameEvents` con varios eventos; lote vacío; valores límite de `tile_x`/`tile_y` y `actor_id` |
| `tests/world_test.cpp` | arar tierra virgen da `SOIL_TILLED`; arar dos veces da uno solo; arar sobre sólido o fuera de FARM, ninguno |
| `tests/world_test.cpp` | regar tierra arada da `SOIL_WATERED`; regar pasto, ninguno |
| `tests/world_test.cpp` | espada sobre enemigo da `ENEMY_HIT`; golpe final da `ENEMY_KILLED`; espada al aire, ninguno |
| `tests/room_test.cpp` | golpe a roca da `ROCK_HIT`; golpe que la rompe da `ROCK_BROKEN`; celda sin roca, ninguno |
| `tests/world_test.cpp` | `WorldUpdateResult.events` trae lo del tick y llega vacío en el tick siguiente |

- Los llamados existentes a `Room::hit_rock` en `tests/dungeon_test.cpp` y `tests/room_test.cpp` se actualizan con un `GameEventLog` local.
- El cliente no tiene tests automáticos. El filtro por zona y radio se verifica a mano con dos clientes: el sonido de otro jugador se escucha cerca y deja de escucharse al alejarse más de 10 tiles o al cambiar de zona.

## Plan de implementación

Son cinco pasos en una rama `feat/game-events` desde `develop`. Cada paso compila y pasa los tests antes del siguiente.

| Paso | Qué | Archivos |
| --- | --- | --- |
| 1 | Tipos y serialización | `common/protocol/protocol_enums.h`, `common/protocol/messages/game_events.h` (nuevo), `common/protocol/server_protocol.{h,cpp}`, `common/protocol/client_protocol.{h,cpp}`, `tests/protocol_test.cpp` |
| 2 | Log y emisores | `server/src/game/game_event_log.{h,cpp}` (nuevo), `server/src/game/farm/farming_system.{h,cpp}`, `server/src/game/dungeon/dungeon.{h,cpp}`, `server/src/game/dungeon/room.{h,cpp}`, `server/src/game/world.{h,cpp}`, `tests/world_test.cpp`, `tests/room_test.cpp`, `tests/dungeon_test.cpp` |
| 3 | Envío desde el server | `server/src/game/world.h` (`WorldUpdateResult`), `server/src/game/game_loop.cpp`, `server/src/game/game_loop_delegate.h`, `server/src/game/match.{h,cpp}`, `server/src/client_handler/server_message.h`, `server/src/client_handler/sender.{h,cpp}`, delegates falsos de `tests/world_test.cpp` y `tests/gift_test.cpp` |
| 4 | Recepción en el cliente | `client/src/network/receiver.{h,cpp}`, `client/src/network/client_network.{h,cpp}` |
| 5 | Audio y precarga de efectos | `client/src/client_app.cpp`, `client/src/game/audio/audio_manager.{h,cpp}`, `client/src/game/audio/sound_catalog.{h,cpp}` |

Los pasos 1 y 2 se pueden mergear solos: todavía no sale nada por la red. Los pasos 3 y 4 van juntos, porque hoy `ReceiverThread` deja de leer ante un opcode desconocido y un cliente sin el paso 4 se desconectaría al primer evento.

## Decisiones y alternativas descartadas

| Tema | Decisión | Descartado y por qué |
| --- | --- | --- |
| Cómo sabe el cliente qué pasó | El server emite eventos | Comparar snapshots (`modified_tiles`): frágil y no cubre pico, espada ni cofres |
| Qué describe un evento | Un hecho del juego (`SOIL_TILLED`) | Eventos de audio ("reproducir plow"): atan el server a la presentación |
| Transporte | Mensaje propio `GAME_EVENTS`, uno por tick | Campo dentro del snapshot: el cliente descarta snapshots salteados y perdería eventos |
| Cómo avisan los sistemas | Registran en un `GameEventLog&` recibido por parámetro | Devolver bools de "sí actuó" (pregunta en vez de avisar) o pasar Farm u otros objetos del dominio a sistemas genéricos |
| Dónde se filtra | En el cliente, por zona y radio | En el server: el radio es presentación, y el snapshot ya va a todos |
| Radio | Corte seco a 10 tiles | Volumen que baja con la distancia (`Mix_SetDistance`): se puede sumar después |

Pregunta abierta: falta que el equipo valide el cambio de protocolo y de `GameLoopDelegate` antes del paso 3.
